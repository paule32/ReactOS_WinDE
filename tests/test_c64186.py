"""Stage 186: native C64 screen, BASIC and real FAT32 integration."""
import _repo  # Set up project imports for direct test execution.
import ctypes as C
import pathlib, subprocess, tempfile, unittest, shutil
import test_c64185 as base
import test_retro30 as r
ROOT=r.ROOT
@unittest.skipUnless(shutil.which('gcc'),'requires GCC')
class C64Stage186(base.C64Editor185):
    @classmethod
    def setUpClass(cls):
        cls.tmp=tempfile.TemporaryDirectory(); dst=pathlib.Path(cls.tmp.name)/'h.so'
        subprocess.run(['gcc','-shared','-fPIC','-O2','-Wall','-Wextra','-Werror','-DREDE_RETRO30','-I',str(ROOT),str(ROOT/'src/tests/c64186_host.c'),str(ROOT/'src/native/fat32.c'),str(ROOT/'src/drivers/usb/hid_keyboard.c'),'-o',str(dst)],check=True)
        cls.lib=C.CDLL(str(dst)); cls.lib.retro_c64_draw.argtypes=[C.c_void_p,C.POINTER(C.c_uint16),C.POINTER(C.c_uint16),C.c_uint32]; cls.lib.retro_wb_key.argtypes=[C.c_uint32]*3; cls.lib.retro_wb_exchange174.argtypes=[C.c_uint]; cls.lib.retro_wb_exchange174.restype=C.c_void_p
        cls.lib.num186.restype=C.c_double; cls.lib.diskread186.argtypes=[C.c_char_p,C.c_void_p,C.c_uint]; cls.lib.diskwrite186.argtypes=[C.c_char_p,C.c_void_p,C.c_uint]; cls.lib.str186.argtypes=[C.c_int,C.c_void_p]
    def string(self,i):
        b=C.create_string_buffer(256); n=self.lib.str186(i,b); return b.raw[:n]
    def test_float_integer_string(self):
        self.enter('A=1.25E1/4:A%=7:A$="HELLO"+" WORLD"')
        self.assertAlmostEqual(self.lib.num186(0),3.125)
        self.assertEqual(self.lib.int186(0),7);self.assertEqual(self.string(0),b'HELLO WORLD')
        self.enter('PRINT A;A%;A$');self.assertIn('3.125',self.text());self.assertIn('HELLO WORLD',self.text())
        self.enter('B$=MID$(A$,7,5):C=LEN(B$):D=ASC(B$)')
        self.assertEqual(self.string(1),b'WORLD');self.assertEqual(self.lib.num186(2),5);self.assertEqual(self.lib.num186(3),87)
        self.enter('E$=LEFT$(A$,2)+RIGHT$(A$,2)');self.assertEqual(self.string(4),b'HELD')
        self.enter('F$=CHR$(0)+"X"');self.assertEqual(self.string(5),b'\0X')
        self.enter('PRINT 1E20');self.assertIn('1E+20',self.text())
        self.enter('G=2^3:H=SQR(2):I=9^0.5:J=EXP(LOG(7))');self.assertAlmostEqual(self.lib.num186(6),8);self.assertAlmostEqual(self.lib.num186(7),2**0.5);self.assertAlmostEqual(self.lib.num186(8),3);self.assertAlmostEqual(self.lib.num186(9),7)
    def test_input_and_get(self):
        for l in ['10 INPUT "NAME,VALUE";A$,B','20 GET C$','30 IF C$="" THEN 20','40 PRINT A$;B;C$','50 END']:self.enter(l)
        self.enter('RUN');self.run_ticks(2);self.assertEqual(self.lib.waiting186(),1)
        self.enter('ALICE,2.5');self.assertEqual(self.lib.waiting186(),0);self.run_ticks(3);self.assertEqual(self.lib.running(),1)
        self.key(a=ord('Z'));self.run_ticks();self.assertEqual(self.lib.running(),0);self.assertEqual(self.string(0),b'ALICE');self.assertEqual(self.string(2),b'Z');self.assertAlmostEqual(self.lib.num186(1),2.5)
    def test_prg_real_fat32_roundtrip(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('10 PRINT "HI"');self.enter('20 REM PRINT');self.enter('SAVE "HELLO",8')
        path=b'C64        /HELLO   PRG';b=C.create_string_buffer(12000);n=self.lib.diskread186(path,b,len(b))
        expected=bytes.fromhex('01 08 0c 08 0a 00 99 20 22 48 49 22 00 18 08 14 00 8f 20 50 52 49 4e 54 00 00 00')
        # independently calculated linked record positions, not just round-trip
        self.assertEqual(b.raw[:n],expected)
        self.enter('SAVE "HELLO",8');self.assertIn('FILE EXISTS',self.text())
        self.enter('NEW');self.assertEqual(self.lib.count(),0);self.assertEqual(self.lib.mount186(0),0)
        self.enter('LOAD "HELLO.PRG",8,0');self.assertEqual(self.lib.count(),2);self.enter('RUN');self.run_ticks();self.assertIn('HI',self.text())
        broken=bytearray(expected);broken[2]=0xff
        self.assertEqual(self.lib.diskwrite186(b'C64        /BAD     PRG',bytes(broken),len(broken)),0)
        self.enter('LOAD "BAD",8');self.assertIn('FILE DATA ERROR',self.text());self.assertEqual(self.lib.count(),2)
        self.enter('NEW');self.enter('10 END');self.enter('SAVE "@0:HELLO",8');n=self.lib.diskread186(path,b,len(b));self.assertEqual(n,10)
    def disk_bytes(self, path=b'C64        /D64_0001D64'):
        data=C.create_string_buffer(174848)
        size=self.lib.diskread186(path,data,len(data))
        self.assertEqual(size,len(data))
        return data.raw

    @staticmethod
    def d64_sector_offset(track,sector):
        sectors=[21]*17+[19]*7+[18]*6+[17]*5
        return (sum(sectors[:track-1])+sector)*256

    def d64_prg_payload(self,image,entry):
        track,sector=entry[3:5]
        result=bytearray()
        for _ in range(683):
            off=self.d64_sector_offset(track,sector)
            block=image[off:off+256]
            track,sector=block[:2]
            if not track:
                return bytes(result+block[2:1+sector])
            result.extend(block[2:])
        self.fail('PRG did not terminate')

    def disk_status_fields(self):
        return (int(self.lib.num186(4)),self.string(12),
                int(self.lib.num186(19)),int(self.lib.num186(18)))

    def test_d64_status_input_reads_and_resets_disk_errors(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('OPEN 15,8,15,"C:/C64/D640002.D64":CLOSE 15')
        self.enter('10 END')
        self.enter('SAVE "ALT",8')
        self.enter('SAVE "ALT",8')
        self.enter('OPEN 7,8,15')
        self.enter('INPUT#7,E,M$,T,S')
        self.assertEqual(self.disk_status_fields(),(63,b'FILE EXISTS',0,0))
        self.enter('INPUT#7,E,M$,T,S')
        self.assertEqual(self.disk_status_fields(),(0,b'OK',0,0))
        self.enter('PRINT#7,"C0:NEU=FEHLT"')
        self.enter('INPUT#15,E,M$,T,S')
        self.assertIn('ILLEGAL QUANTITY ERROR',self.text())
        self.enter('INPUT#7,E,M,T,S')
        self.assertIn('TYPE MISMATCH ERROR',self.text())
        self.assertEqual(self.disk_status_fields(),(0,b'OK',0,0))
        self.enter('INPUT#7,E%,M$,T%,S%')
        self.assertEqual((self.lib.int186(4),self.string(12),self.lib.int186(19),self.lib.int186(18)),
                         (62,b'FILE NOT FOUND',0,0))
        self.enter('PRINT#7,"S0:ALT":INPUT#7,E,M$,T,S')
        self.assertEqual(self.disk_status_fields(),(1,b'FILES SCRATCHED',1,0))
        self.enter('CLOSE 7:OPEN 15,8,15')
        self.enter('INPUT#15,E,M$,T,S')
        self.assertEqual(self.disk_status_fields(),(0,b'OK',0,0))

    def test_d64_program_reads_status_after_failed_dos_commands(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('OPEN 15,8,15,"C:/C64/D640002.D64":CLOSE 15')
        for line in ('10 OPEN 15,8,15,"S0:FEHLT"', '20 INPUT#15,E,M$,T,S',
                     '30 IF E<>62 THEN STOP', '40 PRINT#15,"UNKNOWN":INPUT#15,E,M$,T,S',
                     '50 IF E<>31 THEN STOP', '60 PRINT#15,"V0:"',
                     '70 INPUT#15,E,M$,T,S:PRINT "DOS CHECK COMPLETE"', '80 CLOSE 15'):
            self.enter(line)
        self.enter('SAVE "STATUS",8')
        self.enter('NEW')
        self.enter('LOAD "STATUS",8')
        self.enter('RUN')
        self.run_ticks()
        self.assertIn('DOS CHECK COMPLETE',self.text())
        self.assertNotIn('BREAK IN',self.text())
        self.assertEqual(self.disk_status_fields(),(0,b'OK',0,0))

    def test_d64_status_reports_bad_sector_and_bam_write_location(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('OPEN 15,8,15,"C:/C64/D640002.D64":CLOSE 15')
        self.enter('10 END')
        self.enter('SAVE "ALT",8')
        path=b'C64        /D640002 D64'
        original=self.disk_bytes(path)
        self.enter('OPEN 15,8,15')
        for patch,result in ((bytes((1,0)),(71,b'DIRECTORY ERROR',1,0)),
                             (bytes((36,5)),(66,b'ILLEGAL TRACK OR SECTOR',36,5))):
            damaged=patch+original[2:]
            self.assertEqual(self.lib.diskwrite186(path,damaged,len(damaged)),0)
            self.enter('PRINT#15,"V0:"')
            self.enter('INPUT#15,E,M$,T,S')
            self.assertEqual(self.disk_status_fields(),result)
            self.assertEqual(self.disk_bytes(path),damaged)
        bam=357*256
        damaged=original[:bam+4]+bytes(1)+original[bam+5:]
        self.assertEqual(self.lib.diskwrite186(path,damaged,len(damaged)),0)
        self.lib.d64_fault186(8)
        self.enter('PRINT#15,"V0:"')
        self.enter('INPUT#15,E,M$,T,S')
        self.assertEqual(self.disk_status_fields(),(25,b'WRITE ERROR',18,0))
        self.assertEqual(self.disk_bytes(path),damaged)

    def test_d64_validate_rebuilds_bam_without_temps_and_is_idempotent(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('OPEN 15,8,15,"C:/C64/D640002.D64":CLOSE 15')
        self.enter('10 PRINT "INTACT"')
        for i in range(10):
            self.enter(f'SAVE "FILE{i}",8')
        self.assertEqual(self.lib.d64_mkdir186(b'C64        /D64T0000TMP'),0)
        self.assertEqual(self.lib.d64_fill_temps186(),0)
        allocated=self.lib.d64_allocated186()

        path=b'C64        /D640002 D64'
        bam, directory=357*256,358*256
        expected=bytearray(self.disk_bytes(path))
        expected[directory+32+2]=0x81  # SEQ
        expected[directory+64+2]=0x83  # USR
        expected[bam+0xa2:bam+0xa4]=b'XY'
        expected[bam+0xd4]=0x33
        expected[bam+7]|=0x80  # A bitmap bit outside the physical track.
        damaged=expected.copy()
        damaged[bam+4:bam+144]=bytes(140)
        damaged[bam+5]=1  # Incorrectly free a file sector.
        damaged[bam+7]=0x80
        damaged[bam+4*18+1]=7  # Incorrectly free the BAM and both directory sectors.
        self.assertEqual(self.lib.diskwrite186(path,bytes(damaged),len(damaged)),0)
        self.enter('PRINT#15,"V0:"')
        self.assertIn('ILLEGAL QUANTITY ERROR',self.text())
        self.enter('OPEN 15,8,15')
        self.enter('PRINT#15,"v0:"')
        self.assertIn('D64 BAM REBUILT',self.text())
        self.assertEqual(self.disk_bytes(path),expected)
        self.assertEqual(self.lib.d64_allocated186(),allocated)
        self.assertEqual(self.lib.d64_exists186(b'C64        /D64T0099TMP'),1)
        self.enter('CLOSE 15')

        self.assertEqual(self.lib.mount186(0),0)
        self.lib.d64_fault186(3)
        writes=self.lib.d64_writes186()
        self.enter('OPEN 15,8,15,"V0:":CLOSE 15')
        self.assertIn('D64 BAM OK',self.text())
        self.assertEqual(self.lib.d64_writes186(),writes)
        self.enter('LOAD "$",8')
        self.enter('LIST')
        self.assertIn('654 BLOCKS FREE.',self.text())
        self.enter('LOAD "FILE9",8')
        self.enter('RUN')
        self.run_ticks()
        self.assertIn('INTACT',self.text())

    def test_d64_validate_counts_relative_side_sectors(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('OPEN 15,8,15,"N0:RELATIVE,01":CLOSE 15')
        path=b'C64        /D64_0001D64'
        bam, directory=357*256,358*256
        expected=bytearray(self.disk_bytes(path))
        data=[(t,s) for t in range(1,7) for s in range(21)][:121]
        sides=[(7,0),(7,1)]
        for i,(track,sector) in enumerate(data):
            offset=self.d64_sector_offset(track,sector)
            following=data[i+1] if i+1<len(data) else (0,17)
            expected[offset:offset+2]=bytes(following)
        for i,(track,sector) in enumerate(sides):
            offset=self.d64_sector_offset(track,sector)
            following=sides[1] if i==0 else (0,17)
            expected[offset:offset+4]=bytes((*following,i,16))
            expected[offset+4:offset+8]=bytes((*sides[0],*sides[1]))
            for j,(t,s) in enumerate(data[120*i:120*(i+1)]):
                expected[offset+16+2*j:offset+18+2*j]=bytes((t,s))
        expected[directory+2:directory+5]=bytes((0x84,*data[0]))
        expected[directory+5:directory+21]=b'RELATIVE'+b'\xa0'*8
        expected[directory+21:directory+24]=bytes((*sides[0],16))
        expected[directory+30:directory+32]=(len(data)+len(sides)).to_bytes(2,'little')

        # On disk, all the REL sectors are still marked free.
        self.assertEqual(self.lib.diskwrite186(path,bytes(expected),len(expected)),0)
        for track,sector in data+sides:
            expected[bam+4*track]-=1
            expected[bam+4*track+1+sector//8]&=~(1<<(sector%8))
        self.enter('OPEN 15,8,15,"V0:":CLOSE 15')
        self.assertIn('D64 BAM REBUILT',self.text())
        self.assertEqual(self.disk_bytes(path),expected)
        self.enter('LOAD "$",8')
        self.enter('LIST')
        self.assertIn('541 BLOCKS FREE.',self.text())

        # A contradictory REL index must not cause V0 to free live data.
        expected[self.d64_sector_offset(*sides[1])+17]^=1
        expected[bam+4]=0
        self.assertEqual(self.lib.diskwrite186(path,bytes(expected),len(expected)),0)
        writes=self.lib.d64_writes186()
        self.enter('OPEN 15,8,15,"V0:"')
        self.assertIn('FILE DATA ERROR',self.text())
        self.assertEqual(self.lib.d64_writes186(),writes)
        self.assertEqual(self.disk_bytes(path),expected)

    def test_d64_validate_refuses_ambiguous_chains_and_keeps_old_bam_on_failure(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('OPEN 15,8,15,"C:/C64/D640002.D64":CLOSE 15')
        self.enter('10 END')
        self.enter('SAVE "FIRST",8')
        self.enter('SAVE "SECOND",8')
        path=b'C64        /D640002 D64'
        bam, directory=357*256,358*256
        original=bytearray(self.disk_bytes(path))
        original[bam+4]=0
        command='OPEN 15,8,15,"V0:"'
        for offset,patch in (
            (directory,bytes((18,1))),    # Directory cycle.
            (0,bytes((1,0))),             # File cycle.
            (0,bytes((36,0))),            # Invalid track.
            (directory+35,bytes((1,0))),  # Two files claim the same sector.
            (directory+2,b'\x02'),        # An interrupted save.
            (directory+30,b'\x02'),       # Directory length conflicts with links.
            (bam+0xad,b'GEOS'),            # Auxiliary GEOS directory layout.
        ):
            with self.subTest(offset=offset,patch=patch):
                damaged=original[:offset]+patch+original[offset+len(patch):]
                self.assertEqual(self.lib.diskwrite186(path,bytes(damaged),len(damaged)),0)
                writes=self.lib.d64_writes186()
                self.enter(command)
                self.assertIn('FILE DATA ERROR',self.text())
                self.assertEqual(self.lib.d64_writes186(),writes)
                self.assertEqual(self.disk_bytes(path),damaged)

        self.assertEqual(self.lib.diskwrite186(path,bytes(original),len(original)),0)
        allocated=self.lib.d64_allocated186()
        for fault,message in (
            (2,'DISK ERROR: WRITE D64'),
            (8,'DISK ERROR: WRITE D64'),
            (3,'WRITE PROTECT ERROR'),
            (4,'DISK ERROR: WRITE D64 DIR ENTRY'),
        ):
            self.assertEqual(self.lib.mount186(0),0)
            self.lib.d64_fault186(fault)
            self.enter(command)
            self.assertIn(message,self.text())
            self.assertEqual(self.disk_bytes(path),original)
            if fault!=4:
                self.assertEqual(self.lib.d64_allocated186(),allocated)

    def test_d64_copy_command_creates_independent_prgs_without_temp(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('OPEN 15,8,15,"C:/C64/D640002.D64":CLOSE 15')
        path=b'C64        /D640002 D64'
        self.assertEqual(self.lib.d64_mkdir186(b'C64        /D64T0000TMP'),0)
        self.assertEqual(self.lib.d64_fill_temps186(),0)
        self.enter('10 PRINT "COPIED PROGRAM"')
        self.enter('SAVE "ALT",8')
        before=self.disk_bytes(path)
        directory=358*256
        source_entry=before[directory:directory+32]
        source=self.d64_prg_payload(before,source_entry)
        allocated=self.lib.d64_allocated186()

        self.enter('PRINT#15,"C0:NEU=ALT"')
        self.assertIn('ILLEGAL QUANTITY ERROR',self.text())
        self.enter('OPEN 15,8,15')
        self.enter('PRINT#15,"C0:NEU=FEHLT"')
        self.assertIn('FILE NOT FOUND',self.text())
        self.enter('PRINT#15,"C0:ALT=ALT"')
        self.assertIn('FILE EXISTS',self.text())
        self.enter('PRINT#15,"C0:NEU=ALT=ZWEI"')
        self.assertIn('FILE DATA ERROR',self.text())
        self.assertEqual(self.disk_bytes(path),before)
        self.enter('PRINT#15,"c0:neu=0:alt"')
        self.enter('CLOSE 15')
        self.enter('OPEN 15,8,15,"C0:ZWEI=ALT":CLOSE 15')
        copied=self.disk_bytes(path)
        self.assertEqual(copied[directory:directory+32],source_entry)
        for i,name in ((1,b'NEU'),(2,b'ZWEI')):
            entry=copied[directory+i*32:directory+(i+1)*32]
            self.assertEqual(entry[5:21],name+b'\xa0'*(16-len(name)))
            self.assertNotEqual(entry[3:5],source_entry[3:5])
            self.assertEqual(self.d64_prg_payload(copied,entry),source)
        self.assertEqual(self.lib.d64_exists186(b'C64        /D64T0099TMP'),1)
        self.assertEqual(self.lib.d64_allocated186(),allocated)
        self.enter('OPEN 15,8,15,"C0:NEU=ZWEI"')
        self.assertIn('FILE EXISTS',self.text())
        self.assertEqual(self.disk_bytes(path),copied)
        self.enter('OPEN 15,8,15,"S0:ALT":CLOSE 15')
        self.enter('LOAD "NEU",8')
        self.enter('RUN')
        self.run_ticks()
        self.assertIn('COPIED PROGRAM',self.text())
        self.enter('LOAD "$",8')
        self.enter('LIST')
        self.assertIn('"ZWEI"',self.text())
        self.assertIn('662 BLOCKS FREE.',self.text())

    def test_d64_copy_streams_large_locked_machine_code_prg(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('OPEN 15,8,15,"N0:RAW,01":CLOSE 15')
        path=b'C64        /D64_0001D64'
        image=bytearray(self.disk_bytes(path))
        directory,bam=358*256,357*256
        sectors=[(t,s) for t in range(1,8) for s in range(21)][:130][::-1]
        data=bytes((0,32))+bytes((i*73+11)%256 for i in range(129*254+15))
        for i,(track,sector) in enumerate(sectors):
            off=self.d64_sector_offset(track,sector)
            payload=data[i*254:(i+1)*254]
            successor=sectors[i+1] if i+1<len(sectors) else (0,len(payload)+1)
            image[off:off+2]=bytes(successor)
            image[off+2:off+2+len(payload)]=payload
            image[bam+4*track]-=1
            image[bam+4*track+1+sector//8]&=~(1<<(sector%8))
        image[directory+2:directory+5]=bytes((0xc2,*sectors[0]))
        image[directory+5:directory+21]=b'RAW'+b'\xa0'*13
        image[directory+30:directory+32]=len(sectors).to_bytes(2,'little')
        original=bytes(image)
        self.assertEqual(self.lib.diskwrite186(path,original,len(original)),0)
        self.enter('OPEN 15,8,15,"C0:BINARY=RAW":CLOSE 15')
        self.assertEqual(self.lib.mount186(0),0)
        copied=self.disk_bytes(path)
        self.assertEqual(copied[directory:directory+32],original[directory:directory+32])
        for track,sector in sectors:
            off=self.d64_sector_offset(track,sector)
            self.assertEqual(copied[off:off+256],original[off:off+256])
        target=copied[directory+32:directory+64]
        self.assertEqual(target[2],0x82)
        self.assertEqual(target[5:21],b'BINARY'+b'\xa0'*10)
        self.assertEqual(target[30:32],len(sectors).to_bytes(2,'little'))
        self.assertEqual(self.d64_prg_payload(copied,target),data)
        self.enter('LOAD "$",8')
        self.enter('LIST')
        self.assertIn('404 BLOCKS FREE.',self.text())

    def test_d64_copy_preserves_image_on_errors(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('OPEN 15,8,15,"C:/C64/D640002.D64":CLOSE 15')
        self.enter('10 END')
        self.enter('SAVE "ALT",8')
        path=b'C64        /D640002 D64'
        original=self.disk_bytes(path)
        allocated=self.lib.d64_allocated186()
        directory,bam=358*256,357*256
        command='OPEN 15,8,15,"C0:NEU=ALT"'
        full=bytearray(original)
        for track in range(1,36):
            if track!=18:
                full[bam+4*track:bam+4*track+4]=bytes(4)
        cases=[
            (original[:directory+2]+b'\x81'+original[directory+3:],'FILE DATA ERROR'),
            (original[:directory+2]+b'\x02'+original[directory+3:],'FILE DATA ERROR'),
            (b'\x01\x00'+original[2:],'FILE DATA ERROR'),
            (bytes(full),'DISK FULL ERROR'),
        ]
        for damaged,message in cases:
            self.assertEqual(self.lib.diskwrite186(path,damaged,len(damaged)),0)
            self.enter(command)
            self.assertIn(message,self.text())
            self.assertEqual(self.disk_bytes(path),damaged)
        self.assertEqual(self.lib.diskwrite186(path,original,len(original)),0)
        for fault in (2,8,4):
            self.lib.d64_fault186(fault)
            self.enter(command)
            error='WRITE D64 DIR ENTRY' if fault==4 else 'WRITE D64'
            self.assertIn(f'DISK ERROR: {error}',self.text())
            self.assertEqual(self.disk_bytes(path),original)
            if fault!=4:
                self.assertEqual(self.lib.d64_allocated186(),allocated)
        self.assertEqual(self.lib.mount186(0),0)
        self.enter('LOAD "ALT",8')
        self.assertEqual(self.lib.count(),1)
        self.enter('LOAD "NEU",8')
        self.assertIn('FILE NOT FOUND',self.text())

    def test_d64_save_replace_reuses_directory_slot_and_updates_bam(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('OPEN 15,8,15,"C:/C64/D640002.D64":CLOSE 15')
        path=b'C64        /D640002 D64'
        self.assertEqual(self.lib.d64_mkdir186(b'C64        /D64T0000TMP'),0)
        self.assertEqual(self.lib.d64_fill_temps186(),0)
        self.enter('10 PRINT "ORIGINAL"')
        for n in range(20,100,10):
            self.enter(f'{n} REM '+64*'X')
        self.enter('SAVE "TARGET",8')
        self.enter('NEW')
        self.enter('10 PRINT "NEIGHBOR"')
        self.enter('SAVE "@0:OTHER",8')  # The overwrite form can also create a PRG.
        before=self.disk_bytes(path)
        bam, directory=357*256, 358*256
        neighbor=before[directory+32:directory+64]
        self.assertEqual(neighbor[5:10],b'OTHER')
        self.assertEqual(int.from_bytes(before[directory+30:directory+32],'little'),3)
        allocated=self.lib.d64_allocated186()

        self.enter('10 PRINT "UPDATED"')
        self.enter('SAVE "TARGET",8')
        self.assertIn('FILE EXISTS',self.text())
        self.assertEqual(self.disk_bytes(path),before)
        self.enter('SAVE "@0:TARGET",8')
        shorter=self.disk_bytes(path)
        self.assertEqual(shorter[directory+5:directory+21],b'TARGET'+b'\xa0'*10)
        self.assertEqual(int.from_bytes(shorter[directory+30:directory+32],'little'),1)
        self.assertEqual(shorter[bam+4]-before[bam+4],2)
        self.assertEqual(shorter[directory+32:],before[directory+32:])
        self.assertEqual(self.lib.mount186(0),0)
        self.enter('NEW')
        self.enter('LOAD "TARGET",8')
        self.assertEqual(self.lib.count(),1)
        self.enter('RUN')
        self.run_ticks()
        self.assertIn('UPDATED',self.text())
        self.enter('LOAD "OTHER",8')
        self.enter('RUN')
        self.run_ticks()
        self.assertIn('NEIGHBOR',self.text())

        self.enter('10 PRINT "GROWN"')
        for n in range(20,100,10):
            self.enter(f'{n} REM '+64*'X')
        self.enter('SAVE "@0:TARGET",8')
        grown=self.disk_bytes(path)
        self.assertEqual(grown[directory+32:],shorter[directory+32:])
        self.assertEqual(int.from_bytes(grown[directory+30:directory+32],'little'),3)
        self.assertEqual(grown[bam+4],before[bam+4])
        self.assertEqual(self.lib.d64_allocated186(),allocated)
        self.assertEqual(self.lib.d64_exists186(b'C64        /D64T0099TMP'),1)
        self.enter('LOAD "TARGET",8')
        self.assertEqual(self.lib.count(),9)
        self.enter('RUN')
        self.run_ticks()
        self.assertIn('GROWN',self.text())

    def test_d64_save_replace_refuses_locked_non_prg_and_damaged_targets(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('OPEN 15,8,15,"N0:START,01":CLOSE 15')
        self.enter('10 END')
        self.enter('SAVE "FIRST",8')
        self.enter('SAVE "SECOND",8')
        path=b'C64        /D64_0001D64'
        original=self.disk_bytes(path)
        directory=358*256
        self.enter('10 PRINT "REPLACEMENT"')
        for offset,patch,error in (
            (directory+2,b'\xc2','WRITE PROTECT ERROR'),
            (directory+2,b'\x81','FILE DATA ERROR'),
            (directory+2,b'\x02','FILE DATA ERROR'),
            (0,b'\x01\x00','FILE DATA ERROR'),
            (directory+35,b'\x01\x00','FILE DATA ERROR'),
        ):
            with self.subTest(offset=offset,patch=patch):
                damaged=original[:offset]+patch+original[offset+len(patch):]
                self.assertEqual(self.lib.diskwrite186(path,damaged,len(damaged)),0)
                self.enter('SAVE "@0:FIRST",8')
                self.assertIn(error,self.text())
                self.assertEqual(self.disk_bytes(path),damaged)

    def test_d64_save_replace_can_reuse_old_blocks_on_full_diskette(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('OPEN 15,8,15,"N0:START,01":CLOSE 15')
        self.enter('10 END')
        self.enter('SAVE "FULL",8')
        path=b'C64        /D64_0001D64'
        full=bytearray(self.disk_bytes(path))
        bam=357*256
        for track in range(1,36):
            if track!=18:
                full[bam+4*track:bam+4*track+4]=bytes(4)
        self.assertEqual(self.lib.diskwrite186(path,bytes(full),len(full)),0)
        for n in range(20,100,10):
            self.enter(f'{n} REM '+64*'X')
        self.enter('SAVE "@0:FULL",8')
        self.assertIn('DISK FULL ERROR',self.text())
        self.assertEqual(self.disk_bytes(path),full)

        self.enter('NEW')
        self.enter('10 PRINT "REUSED"')
        self.enter('SAVE "@0:FULL",8')
        after=self.disk_bytes(path)
        self.assertNotEqual(after,full)
        self.assertEqual(after[bam:],full[bam:])
        self.enter('NEW')
        self.enter('LOAD "FULL",8')
        self.enter('RUN')
        self.run_ticks()
        self.assertIn('REUSED',self.text())

    def test_d64_save_replace_keeps_old_program_on_write_failure(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('OPEN 15,8,15,"C:/C64/D640002.D64":CLOSE 15')
        path=b'C64        /D640002 D64'
        self.enter('10 PRINT "OLD PROGRAM"')
        self.enter('SAVE "TARGET",8')
        before=self.disk_bytes(path)
        allocated=self.lib.d64_allocated186()
        self.enter('10 PRINT "NEW PROGRAM"')
        for fault in (2,8,4):
            with self.subTest(fault=fault):
                self.lib.d64_fault186(fault)
                self.enter('SAVE "@0:TARGET",8')
                error='WRITE D64 DIR ENTRY' if fault==4 else 'WRITE D64'
                self.assertIn(f'DISK ERROR: {error}',self.text())
                self.assertEqual(self.disk_bytes(path),before)
                if fault!=4:
                    self.assertEqual(self.lib.d64_allocated186(),allocated)
        self.assertEqual(self.lib.mount186(0),0)
        self.enter('NEW')
        self.enter('LOAD "TARGET",8')
        self.enter('RUN')
        self.run_ticks()
        self.assertIn('OLD PROGRAM',self.text())

    def test_d64_scratch_and_rename_command_channel(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter(r'OPEN 15,8,15,"C:\C64\D64_0002.D64":CLOSE 15')
        path=b'C64        /D64_0002D64'
        self.assertEqual(self.lib.d64_mkdir186(b'C64        /D64T0000TMP'),0)
        self.assertEqual(self.lib.d64_fill_temps186(),0)
        allocated=self.lib.d64_allocated186()
        self.enter('10 PRINT "KEPT DATA"')
        for n in range(20,100,10):
            self.enter(f'{n} REM '+64*'X')
        self.enter('SAVE "OLD",8')
        self.enter('NEW')
        self.enter('10 END')
        self.enter('SAVE "OTHER",8')
        before=self.disk_bytes(path)
        directory=358*256
        bam=357*256
        self.enter('PRINT#15,"S0:OLD"')
        self.assertEqual(self.disk_bytes(path),before)
        self.enter('OPEN 15,8,15')
        self.enter('PRINT#15,"R0:OTHER=OLD"')
        self.assertIn('FILE EXISTS',self.text())
        self.enter('PRINT#15,"S0:*"')
        self.assertIn('FILE DATA ERROR',self.text())
        self.assertEqual(self.disk_bytes(path),before)
        self.enter('PRINT#15,"R0:NEW=0:OLD"')
        self.enter('CLOSE 15')
        renamed=self.disk_bytes(path)
        self.assertEqual(renamed[:directory+5],before[:directory+5])
        self.assertEqual(renamed[directory+5:directory+21],b'NEW'+b'\xa0'*13)
        self.assertEqual(renamed[directory+21:],before[directory+21:])
        self.enter('LOAD "NEW",8')
        self.assertEqual(self.lib.count(),9)
        self.enter('RUN')
        self.run_ticks()
        self.assertIn('KEPT DATA',self.text())
        self.enter('OPEN 15,8,15,"S0:NEW":CLOSE 15')
        scratched=self.disk_bytes(path)
        self.assertEqual(scratched[directory+2:directory+32],bytes(30))
        self.assertEqual(scratched[directory+32:],renamed[directory+32:])
        self.assertEqual(scratched[bam+4]-renamed[bam+4],3)
        self.assertEqual(self.lib.d64_exists186(b'C64        /D64T0099TMP'),1)
        self.assertEqual(self.lib.d64_allocated186(),allocated)
        self.enter('LOAD "$",8')
        self.enter('LIST')
        self.assertIn('"OTHER"',self.text())
        self.assertIn('663 BLOCKS FREE.',self.text())
        self.enter('LOAD "NEW",8')
        self.assertIn('FILE NOT FOUND',self.text())

    def test_d64_failed_update_on_full_fat_keeps_previous_image(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('OPEN 15,8,15,"C:/C64/D640002.D64":CLOSE 15')
        self.enter('10 END')
        self.enter('SAVE "KEEP",8')
        path=b'C64        /D640002 D64'
        before=self.disk_bytes(path)
        self.lib.d64_fill_fat186()
        self.enter('OPEN 15,8,15,"S0:KEEP"')
        self.assertIn('DISK FULL ERROR: FAT32',self.text())
        self.assertEqual(self.disk_bytes(path),before)

    def test_d64_failed_seed_or_edit_keeps_previous_image(self):
        self.assertEqual(self.lib.mount186(1),0)
        path=b'C64        /D640002 D64'
        self.enter('OPEN 15,8,15,"C:/C64/D640002.D64":CLOSE 15')
        self.enter('10 END')
        self.enter('SAVE "KEEP",8')
        before=self.disk_bytes(path)
        allocated=self.lib.d64_allocated186()
        dir_name=358*256+5
        for fault in (2,7):
            self.lib.d64_fault186(fault)
            self.enter('OPEN 15,8,15,"R0:NEXT=KEEP"')
            self.assertIn('DISK ERROR: WRITE D64',self.text())
            self.assertEqual(self.disk_bytes(path),before)
            self.assertEqual(self.lib.d64_allocated186(),allocated)
        self.enter('OPEN 15,8,15,"R0:NEXT=KEEP":CLOSE 15')
        self.assertEqual(self.disk_bytes(path)[dir_name:dir_name+4],b'NEXT')
        self.assertEqual(self.lib.d64_allocated186(),allocated)

    def test_d64_failed_publish_preserves_both_chains(self):
        command='OPEN 15,8,15,"C:/C64/D640002.D64":CLOSE 15'
        path=b'C64        /D640002 D64'
        dir_name=358*256+5
        for fault in (4,5,6):
            with self.subTest(fault=fault):
                self.assertEqual(self.lib.mount186(1),0)
                self.assertEqual(self.lib.d64_mkdir186(b'C64        '),0)
                directory_clusters=self.lib.d64_allocated186()
                self.enter(command)
                self.enter('10 END')
                self.enter('SAVE "KEEP",8')
                before=self.disk_bytes(path)
                allocated=self.lib.d64_allocated186()
                self.lib.d64_fault186(fault)
                self.enter('OPEN 15,8,15,"R0:NEXT=KEEP"')
                message='D64 UPDATED: FAT32 CLEANUP ERROR' if fault==6 else 'DISK ERROR: WRITE D64 DIR ENTRY'
                self.assertIn(message,self.text())
                self.assertEqual(self.lib.d64_allocated186(),2*allocated-directory_clusters)
                self.enter('OPEN 15,8,15,"S0:KEEP"')
                self.assertIn('WRITE PROTECT ERROR',self.text())
                self.assertEqual(self.lib.mount186(0),0)
                self.enter(command)
                current=self.disk_bytes(path)
                if fault==4:
                    self.assertEqual(current,before)
                else:
                    self.assertEqual(current[:dir_name],before[:dir_name])
                    self.assertEqual(current[dir_name:dir_name+4],b'NEXT')
                    self.assertEqual(current[dir_name+4:],before[dir_name+4:])

    def test_d64_scratch_keeps_locked_and_damaged_images(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('OPEN 15,8,15,"N0:START,01":CLOSE 15')
        self.enter('10 END')
        self.enter('SAVE "FIRST",8')
        self.enter('SAVE "SECOND",8')
        path=b'C64        /D64_0001D64'
        original=self.disk_bytes(path)
        directory=358*256
        for offset,patch,error in (
            (directory+2,b'\xc2','WRITE PROTECT ERROR'),
            (0,b'\x01\x00','FILE DATA ERROR'),
            (directory+35,b'\x01\x00','FILE DATA ERROR'),
        ):
            damaged=original[:offset]+patch+original[offset+len(patch):]
            self.assertEqual(self.lib.diskwrite186(path,damaged,len(damaged)),0)
            self.enter('OPEN 15,8,15,"S0:FIRST"')
            self.assertIn(error,self.text())
            self.assertEqual(self.disk_bytes(path),damaged)

    def test_d64_basic_create_save_reload_and_verify_geometry(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('OPEN 15,8,15,"N0:START,01":CLOSE 15')
        self.assertIn('D64 MOUNTED',self.text())
        blank=self.disk_bytes()
        bam=blank[357*256:358*256]
        self.assertEqual(bam[:4],b'\x12\x01A\0')
        self.assertEqual(bam[0x90:0xa0],b'START'+b'\xa0'*11)
        self.assertEqual(bam[0xa2:0xa7],b'01\xa02A')
        self.assertEqual([bam[i*4] for i in [1,17,18,24,25,30,31,35]],
                         [21,21,17,19,18,18,17,17])
        self.assertEqual(bam[18*4+1]&3,0)
        self.assertEqual(blank[358*256:359*256],b'\0\xff'+bytes(254))
        self.enter('10 PRINT "HELLO FROM D64"')
        for n in range(20,100,10):
            self.enter(f'{n} REM '+64*'X')
        self.enter('SAVE "START",8')
        written=self.disk_bytes()
        entry=written[358*256:358*256+32]
        self.assertEqual(entry[2:10],b'\x82\x01\x00START')
        self.assertEqual(int.from_bytes(entry[30:32],'little'),3)
        self.assertEqual(written[:4],b'\x01\x01\x01\x08')
        self.assertEqual(written[2*256],0)
        self.assertEqual(written[357*256+4],18)
        self.enter('SAVE "START",8')
        self.assertIn('FILE EXISTS',self.text())
        self.assertEqual(self.disk_bytes(),written)
        self.enter('OPEN 15,8,15,"N0:OTHER,02"')
        self.assertIn('FILE EXISTS',self.text())
        self.assertEqual(self.disk_bytes(),written)
        self.enter('NEW')
        self.assertEqual(self.lib.mount186(0),0)
        self.assertEqual(self.lib.retro_c64_draw(self.rom,self.scene,self.fb,self.stride*2),0)
        self.enter(r'LOAD "C:\C64\D64_0001.D64",8')
        self.assertEqual(self.lib.count(),0)
        self.enter('LOAD "*",8')
        self.assertEqual(self.lib.count(),9)
        self.enter('RUN'); self.run_ticks()
        self.assertIn('HELLO FROM D64',self.text())
        self.enter('OPEN 15,8,15,"X:DETACH":CLOSE 15')
        self.enter('SAVE "FLAT",8')
        flat=C.create_string_buffer(1024)
        size=self.lib.diskread186(b'C64        /FLAT    PRG',flat,len(flat))
        expected=written[2:256]+written[258:512]+written[514:513+written[513]]
        self.assertEqual(flat.raw[:size],expected)

    def test_d64_named_volume_and_invalid_image_do_not_switch_device(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('OPEN 1,8,15,"N0:SECOND,02,C:/C64/D64_0002.D64":CLOSE 1')
        expected=self.disk_bytes(b'C64        /D64_0002D64')
        self.assertEqual(expected[357*256+0x90:357*256+0x96],b'SECOND')
        self.assertEqual(self.lib.diskwrite186(b'C64        /BAD     D64',b'BAD',3),0)
        self.enter(r'LOAD "C:\C64\BAD.D64",8')
        self.assertIn('FILE DATA ERROR',self.text())
        self.enter('10 END'); self.enter('SAVE "KEEP",8')
        written=self.disk_bytes(b'C64        /D64_0002D64')
        self.assertEqual(written[358*256+5:358*256+9],b'KEEP')
        corrupt=bytearray(written)
        corrupt[0:2]=b'\x01\0'  # The PRG sector points to itself.
        self.assertEqual(self.lib.diskwrite186(b'C64        /LOOP    D64',bytes(corrupt),len(corrupt)),0)
        self.enter('LOAD "LOOP.D64",8'); self.enter('LOAD "KEEP",8')
        self.assertIn('FILE DATA ERROR',self.text())
        self.assertEqual(self.lib.count(),1)

    def test_d64_open_slashes_with_all_temp_names_occupied(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.assertEqual(self.lib.d64_mkdir186(b'C64        '),0)
        temp=b'C64        /D64T0000TMP'
        self.assertEqual(self.lib.d64_mkdir186(temp),0)
        self.assertEqual(self.lib.d64_fill_temps186(),0)
        self.enter('OPEN 15,8,15,"C:/C64/D640002.D64"')
        self.assertIn('D64 MOUNTED',self.text())
        path=b'C64        /D640002 D64'
        self.assertEqual(self.disk_bytes(path)[357*256+0x90:357*256+0x99],b'D640002\xa0\xa0')
        self.assertEqual(self.lib.d64_exists186(temp),1)
        self.assertEqual(self.lib.d64_exists186(b'C64        /D64T0099TMP'),1)
        self.enter('CLOSE 15')
        self.enter('LOAD "$",8')
        self.enter('LIST')
        self.assertIn('664 BLOCKS FREE.',self.text())

    def test_d64_open_distinguishes_directory_and_write_errors(self):
        self.assertEqual(self.lib.mount186(1),0)
        command='OPEN 15,8,15,"C:/C64/D640002.D64"'
        path=b'C64        /D640002 D64'
        writes=self.lib.d64_writes186()
        self.lib.d64_fault186(1)
        self.enter(command)
        self.assertIn('DISK ERROR: FAT32 DIRECTORY',self.text())
        self.assertEqual(self.lib.d64_writes186(),writes)
        self.assertEqual(self.lib.d64_exists186(path),0)
        self.lib.d64_fault186(2)
        self.enter(command)
        self.assertIn('DISK ERROR: WRITE D64',self.text())
        self.assertEqual(self.lib.d64_exists186(path),0)
        self.assertEqual(self.lib.d64_exists186(b'C64        /D64T0000TMP'),0)
        self.lib.d64_fault186(3)
        self.enter(command)
        self.assertIn('WRITE PROTECT ERROR',self.text())
        self.assertEqual(self.lib.d64_exists186(path),0)
        self.assertEqual(self.lib.mount186(0),0)
        self.enter(command)
        self.assertIn('D64 MOUNTED',self.text())
        self.assertEqual(self.lib.d64_exists186(path),1)
        self.enter('CLOSE 15')
        before=self.disk_bytes(path)
        self.lib.d64_fault186(3)
        writes=self.lib.d64_writes186()
        self.enter(command)
        self.assertIn('D64 MOUNTED',self.text())
        self.assertEqual(self.lib.d64_writes186(),writes)
        self.assertEqual(self.disk_bytes(path),before)

    def test_d64_open_full_fat_is_distinct_from_full_d64(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.assertEqual(self.lib.d64_mkdir186(b'C64        '),0)
        self.lib.d64_fill_fat186()
        self.enter('OPEN 15,8,15,"C:/C64/D640002.D64"')
        self.assertIn('DISK FULL ERROR: FAT32',self.text())
        self.assertEqual(self.lib.d64_exists186(b'C64        /D640002 D64'),0)

    def test_d64_open_numeric_name_flushes_before_publishing(self):
        command='OPEN 15,8,15,"C:/C64/0002.D64"'
        path=b'C64        /0002    D64'
        self.assertEqual(self.lib.mount186(1),0)
        self.assertEqual(self.lib.d64_mkdir186(b'C64        '),0)
        self.enter(command)
        self.assertIn('D64 MOUNTED',self.text())
        self.assertIn((self.lib.d64_staged186(),self.lib.d64_flushes186()),
                      ((342,3),(344,1)))
        data=self.disk_bytes(path)
        bam=self.d64_sector_offset(18,0)
        self.assertEqual(data[bam+0x90:bam+0x98],b'0002\xa0\xa0\xa0\xa0')
        self.enter('CLOSE 15')
        self.assertEqual(self.lib.mount186(0),0)
        writes=self.lib.d64_writes186()
        self.enter(command)
        self.assertIn('D64 MOUNTED',self.text())
        self.assertEqual(self.lib.d64_writes186(),writes)
        self.enter('CLOSE 15')

    def test_d64_open_reports_payload_fat_and_flush_faults(self):
        command='OPEN 15,8,15,"C:/C64/0002.D64"'
        path=b'C64        /0002    D64'
        cases=(
            (2, 'WRITE D64', (25,b'WRITE ERROR',17,20)),
            (9, 'FAT32 MIRROR MISMATCH', (71,b'DIRECTORY ERROR',0,0)),
            (10, 'READ FAT32 TABLE', (20,b'READ ERROR',0,0)),
            (11, 'WRITE FAT32 TABLE', (25,b'WRITE ERROR',0,0)),
            (12, 'FLUSH D64', (25,b'WRITE ERROR',0,0)),
        )
        for fault,message,status in cases:
            with self.subTest(fault=fault):
                self.assertEqual(self.lib.mount186(1),0)
                self.assertEqual(self.lib.d64_mkdir186(b'C64        '),0)
                clusters=self.lib.d64_allocated186()
                self.lib.d64_fault186(fault)
                self.enter(command)
                self.assertIn('DISK ERROR: '+message,self.text())
                self.assertEqual(self.lib.d64_exists186(path),0)
                self.assertEqual(self.lib.d64_allocated186(),clusters)
                self.enter('OPEN 15,8,15')
                self.enter('INPUT#15,E,M$,T,S')
                self.assertEqual(self.disk_status_fields(),status)
                self.enter('CLOSE 15')

    def test_d64_open_ambiguous_directory_write_keeps_chain_safe(self):
        command='OPEN 15,8,15,"C:/C64/D640002.D64"'
        path=b'C64        /D640002 D64'
        for fault in (4,5):
            self.assertEqual(self.lib.mount186(1),0)
            self.lib.d64_fault186(fault)
            self.enter(command)
            self.assertIn('DISK ERROR: WRITE D64 DIR ENTRY',self.text())
            if fault==4:
                self.assertEqual(self.lib.d64_exists186(path),0)
                self.enter(command)
                self.assertIn('WRITE PROTECT ERROR',self.text())
            else:
                self.assertEqual(self.lib.d64_exists186(path),1)
                self.assertEqual(self.lib.mount186(0),0)
                self.enter(command)
                self.assertIn('D64 MOUNTED',self.text())
                self.assertEqual(self.disk_bytes(path)[357*256:357*256+3],bytes((18,1,65)))
                self.enter('CLOSE 15')

    def test_d64_named_open_and_basic_directory(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter(r'OPEN 15,8,15,"C:\C64\D64_0002.D64":CLOSE 15')
        self.assertIn('D64 MOUNTED',self.text())
        path=b'C64        /D64_0002D64'
        self.assertEqual(self.disk_bytes(path)[357*256+0x90:357*256+0x98],b'D64_0002')
        self.enter('LOAD "$",8'); self.enter('LIST')
        self.assertIn('0 "D64_0002" 01 2A',self.text())
        self.assertIn('664 BLOCKS FREE.',self.text())
        self.enter('10 PRINT "BASIC PROGRAM"')
        self.enter('SAVE "START",8')
        before=self.disk_bytes(path)
        self.enter(r'OPEN 15,8,15,"C:\C64\D64_0002.D64":CLOSE 15')
        self.assertEqual(self.disk_bytes(path),before)
        self.enter('LOAD "$",8'); self.enter('LIST')
        self.assertIn('1 "START" PRG',self.text())
        self.assertIn('663 BLOCKS FREE.',self.text())
        self.assertEqual(self.lib.count(),1)
        self.enter('LIST 10')
        self.assertIn('10 PRINT "BASIC PROGRAM"',self.text())
        self.enter('RUN'); self.run_ticks()
        self.assertTrue(any(line.strip()=='BASIC PROGRAM' for line in self.lines()))
        self.assertEqual(self.disk_bytes(path),before)
        self.enter('OPEN 15,8,15,"X:DETACH":CLOSE 15')
        self.enter('LOAD "$",8')
        self.assertIn('FILE NOT FOUND',self.text())

    def test_d64_directory_pages_and_petscii_attributes(self):
        self.assertEqual(self.lib.mount186(1),0)
        self.enter('OPEN 15,8,15,"LONG.D64":CLOSE 15')
        self.enter('10 END')
        for n in range(20):
            self.enter(f'SAVE "DIR{n:02}",8')
        path=b'C64        /LONG    D64'
        data=bytearray(self.disk_bytes(path))
        start=358*256
        self.assertEqual(data[start],18)  # The directory spans several sectors.
        data[start+2]=0x41  # Open, locked SEQ entry.
        data[start+5]=147   # CLEAR SCREEN in PETSCII must display safely.
        self.assertEqual(self.lib.diskwrite186(path,bytes(data),len(data)),0)
        self.enter('LOAD "$",8'); self.enter('LIST')
        self.assertIn('1 "?IR00" *SEQ<',self.text())
        self.assertIn('1 "DIR17" PRG',self.text())
        self.assertIn('SPACE: MORE',self.text())
        self.assertNotIn('BLOCKS FREE.',self.text())
        self.key(a=ord(' '))
        self.assertIn('1 "DIR19" PRG',self.text())
        self.assertIn('644 BLOCKS FREE.',self.text())
        self.enter('LIST'); self.key(1,27)  # Stop a second listing at the page break.
        self.enter('NEW'); self.enter('LIST')
        self.assertEqual(self.lib.count(),0)
        self.assertEqual(self.disk_bytes(path),data)

    def test_vic_bitmap_sprite_and_mirrors(self):
        p=self.lib.poke186;q=self.lib.peek186
        p(0xd060,2);self.assertEqual(q(0xd020),2);self.assertEqual(self.scene[0],r.rgb(136,0,0))
        p(0xd018,0x18);p(0xd011,0x3b);p(1024,0x21);p(8192,128)
        self.assertEqual(self.scene[100*800+80],r.rgb(136,0,0));self.assertEqual(self.scene[100*800+82],65535)
        p(0xd011,0x1b);p(0xd018,0x14);p(2040,32);p(2048,128);p(0xd000,24);p(0xd001,50);p(0xd027,5);p(0xd015,1)
        self.assertEqual(self.scene[100*800+80],r.rgb(0,204,85));p(0xd015,0)
        self.assertEqual(self.lib.peek186(0xd018),0x14)
    def test_cia_timers_matrix_and_sid(self):
        p=self.lib.poke186;q=self.lib.peek186
        p(0xdc04,100);p(0xdc05,0);p(0xdc0d,0x81);p(0xdc0e,0x19);self.run_ticks(1);self.assertEqual(q(0xdc0d),129);self.assertEqual(q(0xdc0d),0);self.assertEqual(q(0xdc0e)&1,0)
        p(0xdc02,255);p(0xdc00,253);self.key(30,65);self.assertEqual(q(0xdc01)&4,0);self.key(30,0,1);self.assertEqual(q(0xdc01)&4,4)
        before=q(0xdc08);self.run_ticks(10);self.assertEqual(q(0xdc08),(before+1)%10)
        p(0xdd0b,0x82);p(0xdd0a,0x34);p(0xdd09,0x56);p(0xdd08,7);self.assertEqual([q(x) for x in (0xdd0b,0xdd0a,0xdd09,0xdd08)],[0x82,0x34,0x56,7]);self.run_ticks(10);self.assertEqual(q(0xdd08),8)
        p(0xd400,0x34);p(0xd401,0x12);p(0xd418,15);p(0xd406,0xf0);p(0xd404,0x21);self.assertGreater(self.lib.audio186(),0);self.run_ticks(1);self.assertIn(self.lib.pcmcount186(),(220,221));self.assertTrue(any(self.lib.pcm186(i) for i in range(self.lib.pcmcount186())));p(0xd404,0x20);self.assertEqual(self.lib.audio186(),0)
        p(0xd40e,1);p(0xd414,0xf0);p(0xd412,0x11);self.run_ticks(5);self.assertGreater(q(0xd41c),0)
if __name__=='__main__':unittest.main()
