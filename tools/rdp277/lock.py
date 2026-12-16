"""Local PIN challenge drawn before any guest pixels or input are exposed."""
from .protocol import WIDTH, HEIGHT

# A small fixed font keeps the server independent of GUI and font packages.
GLYPHS = {
    '0':'75557','1':'26227','2':'71747','3':'71717','4':'55711','5':'74717',
    '6':'74757','7':'71111','8':'75757','9':'75717','A':'25755','B':'65656',
    'C':'34443','D':'65556','E':'74647','F':'74644','G':'34553','H':'55755',
    'I':'72227','K':'55655','L':'44447','M':'57755','N':'57775','O':'25552',
    'P':'65644','Q':'25573','R':'65655','S':'34216','T':'72222','U':'55557',
    'V':'55552','W':'55775','X':'55255','Y':'55222','Z':'71247',' ':'00000',
}


def lock_screen(index, digits, wrong):
    buf = bytearray(b'\xc3\x10' * WIDTH * HEIGHT)

    def rect(x, y, w, h, color):
        row = color.to_bytes(2, 'little') * w
        for k in range(y, y+h):
            start = (k*WIDTH+x)*2
            buf[start:start+2*w] = row

    def text(y, string, scale, color):
        x = (WIDTH-(len(string)*4-1)*scale)//2
        for ch in string:
            for top, bits in enumerate(GLYPHS[ch]):
                for i in range(3):
                    if int(bits) & (4 >> i):
                        rect(x+i*scale, y+top*scale, scale, scale, color)
            x += 4*scale

    rect(124, 114, 552, 372, 0x1927)
    rect(124, 114, 552, 5, 0x36ba)
    text(161, 'REACTOS DE', 8, 0xffff)
    text(228, f'DESKTOP {index:02}', 4, 0x6ebb)
    text(290, 'PIN FALSCH' if wrong else 'PIN EINGEBEN', 5, 0xfc87 if wrong else 0xffff)
    for i in range(8):
        rect(246+40*i, 350, 28, 32, 0x36ba if i < digits else 0x326b)
    text(427, 'MIT ENTER BESTAETIGEN', 4, 0xb638)
    return buf


def pin_key(event):
    if event[0] != 'key' or not event[3]:
        return ''
    n = event[1]
    if n == 28:
        return 'enter'
    if n == 14:
        return 'back'
    if not event[2] and 2 <= n <= 11:
        return str((n-1) % 10)
    if not event[2]:
        return dict(zip((82,79,80,81,75,76,77,71,72,73), '0123456789')).get(n, '')
    return ''
