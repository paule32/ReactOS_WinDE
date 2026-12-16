"""One loopback-only RDP endpoint and one reverse QEMU endpoint per slot."""
import asyncio
import contextlib
import datetime
import hashlib
import hmac
import ipaddress
import secrets
import ssl
import tempfile
from pathlib import Path
from .lock import lock_screen, pin_key
from .protocol import ProtocolError, RDP, bitmap_updates, data_pdu, le
from .qemu import Console, SCREEN

HOST = '127.0.0.1'


def tls_context():
    """Create a fresh TLS key per run. Never install a system trust anchor."""
    from cryptography import x509
    from cryptography.hazmat.primitives import hashes, serialization as enc
    from cryptography.hazmat.primitives.asymmetric import rsa
    from cryptography.x509.oid import NameOID, ExtendedKeyUsageOID

    key = rsa.generate_private_key(public_exponent=65537, key_size=2048)
    name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, HOST)])
    now = datetime.datetime.now(datetime.timezone.utc)
    cert = (x509.CertificateBuilder().subject_name(name).issuer_name(name)
            .serial_number(x509.random_serial_number()).public_key(key.public_key())
            .not_valid_before(now-datetime.timedelta(minutes=5))
            .not_valid_after(now+datetime.timedelta(days=30))
            .add_extension(x509.SubjectAlternativeName([x509.IPAddress(ipaddress.ip_address(HOST)),
                                                       x509.DNSName('localhost')]), False)
            .add_extension(x509.ExtendedKeyUsage([ExtendedKeyUsageOID.SERVER_AUTH]), False)
            .sign(key, hashes.SHA256()))
    ctx = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    ctx.minimum_version = ssl.TLSVersion.TLSv1_2
    ctx.options |= ssl.OP_NO_COMPRESSION
    with tempfile.TemporaryDirectory() as work:
        pem = Path(work)/'session.pem'
        pem.write_bytes(cert.public_bytes(enc.Encoding.PEM) +
                        key.private_bytes(enc.Encoding.PEM, enc.PrivateFormat.PKCS8, enc.NoEncryption()))
        ctx.load_cert_chain(pem)
    return ctx, hashlib.sha256(cert.public_bytes(enc.Encoding.DER)).hexdigest().upper()


async def close(writer):
    writer.close()
    with contextlib.suppress(OSError, TimeoutError):
        await asyncio.wait_for(writer.wait_closed(), 2)


async def transmit(rdp, pixels, box):
    for i, strip in enumerate(bitmap_updates(pixels, box)):
        rdp.writer.write(strip)
        if i % 8 == 7:
            await rdp.writer.drain()
            await asyncio.sleep(0)
    await rdp.writer.drain()


class Desktop:
    def __init__(self, index, context, log=print):
        self.index, self.context, self.log = index, context, log
        self.console = None
        self.backend = self.busy = False
        self.ready = asyncio.Event()
        self.pin = None
        self.failures = 0
        self.retry_after = 0

    def notice(self, message):
        self.log(f'DE {self.index:02} | {message}')

    def new_pin(self):
        self.pin = f'{secrets.randbelow(100000000):08d}'
        self.failures = 0
        self.notice('Einmal-PIN ' + self.pin)

    async def accept_vm(self, reader, writer):
        if self.backend:
            return await close(writer)
        self.backend = True
        vm = Console(reader, writer)
        try:
            await asyncio.wait_for(vm.hello(), 10)
            # Do not let a new VM inherit an old remote client's access.
            self.console = vm
            self.new_pin()
            self.ready.set()
            await vm.run()
        except (OSError, EOFError, ProtocolError, TimeoutError) as exc:
            self.notice('QEMU getrennt (' + type(exc).__name__ + ')')
        finally:
            self.ready.clear()
            self.console = self.pin = None
            self.backend = False
            vm.closed.set()
            await close(writer)

    async def unlock(self, rdp, stream):
        digits, wrong, painted = '', False, False
        async for message in stream:
            if message != 'refresh':
                changed = False
                for event in message:
                    key = pin_key(event)
                    if not key:
                        continue
                    changed = True
                    wrong = False
                    if key == 'enter':
                        if self.pin and hmac.compare_digest(self.pin, digits):
                            self.pin = None
                            return
                        self.failures += 1
                        digits, wrong = '', True
                        if self.failures >= 3:
                            self.retry_after = asyncio.get_running_loop().time()+10
                            self.new_pin()
                            raise ProtocolError('PIN gesperrt')
                    elif key == 'back':
                        digits = digits[:-1]
                    elif len(digits) < 8:
                        digits += key
                if not changed:
                    continue
            if not rdp.suppressed:
                box = SCREEN if not painted or message == 'refresh' else (200, 280, 600, 390)
                await transmit(rdp, lock_screen(self.index, len(digits), wrong), box)
                painted = True
        raise EOFError

    async def send_screen(self, vm, rdp):
        vm.damage(*SCREEN)
        while True:
            await vm.changed.wait()
            vm.changed.clear()
            if rdp.suppressed:
                continue
            box, vm.dirty = vm.dirty, None
            if box:
                await asyncio.wait_for(transmit(rdp, vm.pixels, box), 15)

    async def input(self, vm, stream):
        async for message in stream:
            if message == 'refresh':
                vm.damage(*SCREEN)
            else:
                for event in message:
                    if event[0] == 'key':
                        vm.key(*event[1:])
                    else:
                        vm.pointer(*event[1:])
                await vm.writer.drain()
                await asyncio.sleep(0)

    async def session(self, vm, rdp):
        async with asyncio.timeout(45):
            await rdp.negotiate(self.context)
        stream = rdp.incoming()
        async with asyncio.timeout(120):
            await self.unlock(rdp, stream)
        if vm.closed.is_set() or self.console is not vm:
            return
        self.notice('RDP verbunden')
        vm.watching = True
        # Hide the extra Windows pointer. The DE cursor is in the framebuffer.
        rdp.writer.write(data_pdu(27, le(1, 0, 0, 0)))
        tasks = [asyncio.create_task(self.send_screen(vm, rdp)),
                 asyncio.create_task(self.input(vm, stream))]
        try:
            done, _ = await asyncio.wait(tasks, return_when=asyncio.FIRST_COMPLETED)
            for task in done:
                task.result()
        finally:
            for task in tasks:
                task.cancel()
            await asyncio.gather(*tasks, return_exceptions=True)
            vm.watching = False
            if not vm.closed.is_set():
                vm.release()
                self.new_pin()

    async def accept_client(self, reader, writer):
        vm = self.console
        if self.busy or not vm or asyncio.get_running_loop().time() < self.retry_after:
            return await close(writer)
        self.busy = True
        tasks = [asyncio.create_task(self.session(vm, RDP(reader, writer))),
                 asyncio.create_task(vm.closed.wait())]
        try:
            done, _ = await asyncio.wait(tasks, return_when=asyncio.FIRST_COMPLETED)
            for task in done:
                task.result()
        except (OSError, EOFError, ProtocolError, TimeoutError) as exc:
            self.notice('RDP getrennt (' + (str(exc) if isinstance(exc, ProtocolError)
                                            else type(exc).__name__) + ')')
        finally:
            for task in tasks:
                task.cancel()
            await asyncio.gather(*tasks, return_exceptions=True)
            self.busy = False
            await close(writer)
