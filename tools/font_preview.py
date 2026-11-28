"""Host-side TrueType preview and project-local installation. No guest dependencies."""
from pathlib import Path
import hashlib
import struct
from io import BytesIO
from PIL import Image, ImageDraw, ImageFont

SIZES = (10, 14, 18, 24, 32, 48)
SAMPLE = 'ReactOS DE 2026 - AaBbCc 0123456789'
FONT_DIR = Path(__file__).resolve().parents[1] / 'fonts'
MAX_BYTES = 16 * 1024 * 1024


def load_ttf(path):
    with Path(path).open('rb') as f:
        data = f.read(MAX_BYTES + 1)
    if len(data) > MAX_BYTES or data[:4] != b'\x00\x01\x00\x00':
        raise ValueError('Nur TrueType-SFNT (.ttf), maximal 16 MiB.')
    font = ImageFont.truetype(BytesIO(data), 24)
    return data, font.getname()


def preview(data, text=SAMPLE):
    canvas = Image.new('RGB', (1100, 490), '#ffffff')
    draw = ImageDraw.Draw(canvas)
    y = 10
    for size in SIZES:
        font = ImageFont.truetype(BytesIO(data), size)
        draw.text((10, y), f'{size} px', fill='black')
        draw.text((85, y), text, font=font, fill='black')
        y += size + 22
    return canvas


def rasterize_text(data, text, size):
    """Return a tightly packed antialiased L-mode mask for gfx_alpha_mask."""
    if not 1 <= size <= 128 or not text or len(text) > 256:
        raise ValueError('Text oder Schriftgroesse ausserhalb des Bereichs')
    font = ImageFont.truetype(BytesIO(data), size)
    left, top, right, bottom = font.getbbox(text)
    width, height = max(1, right-left), max(1, bottom-top)
    mask = Image.new('L', (width,height))
    ImageDraw.Draw(mask).text((-left,-top), text, font=font, fill=255)
    return mask


def export_mask(data, path, text=SAMPLE, size=24):
    mask = rasterize_text(data, text, size)
    # RMK1, little endian width/height, then tightly packed coverage bytes.
    Path(path).write_bytes(struct.pack('<4sII', b'RMK1', *mask.size)+mask.tobytes())


def install(data, directory=FONT_DIR):
    # Install exactly the validated snapshot, not a possibly changed source file.
    ImageFont.truetype(BytesIO(data), 24)
    directory = Path(directory)
    directory.mkdir(parents=True, exist_ok=True)
    dest = directory / (hashlib.sha256(data).hexdigest() + '.ttf')
    if dest.exists():
        if dest.read_bytes() != data:
            raise ValueError('Dateikonflikt im Font-Verzeichnis')
    else:
        with dest.open('xb') as f:
            f.write(data)
    return dest


def main():
    import tkinter as tk
    from tkinter import filedialog, messagebox
    from PIL import ImageTk
    win = tk.Tk()
    win.title('ReactOS DE - Font Vorschau (Host)')
    win.geometry('1120x550')
    status = tk.StringVar(value='Datei > TTF laden')
    label = tk.Label(win, bg='white')
    label.pack(fill='both', expand=True)
    tk.Label(win, textvariable=status, anchor='w').pack(fill='x')
    state = {}
    def open_font():
        p = filedialog.askopenfilename(filetypes=[('TrueType', '*.ttf')])
        if not p:
            return
        try:
            data, name = load_ttf(p)
            photo = ImageTk.PhotoImage(preview(data))
        except Exception as e:
            messagebox.showerror('Font', str(e)); return
        state.update(data=data, photo=photo)
        label.configure(image=photo)
        status.set(' / '.join(name))
        menu.entryconfigure('Font installieren', state='normal')
        menu.entryconfigure('Textmaske exportieren', state='normal')
    def install_font():
        try:
            dest = install(state['data'])
            status.set(f'Projektlokal installiert: {dest.name}')
        except Exception as e:
            messagebox.showerror('Font', str(e))
    def save_mask():
        p = filedialog.asksaveasfilename(defaultextension='.rmk', filetypes=[('ReactOS mask', '*.rmk')])
        if p:
            try:
                export_mask(state['data'], p)
                status.set('Maske exportiert: '+p)
            except Exception as e:
                messagebox.showerror('Font', str(e))
    bar = tk.Menu(win)
    menu = tk.Menu(bar, tearoff=False)
    menu.add_command(label='TTF laden', command=open_font)
    menu.add_command(label='Font installieren', command=install_font, state='disabled')
    menu.add_command(label='Textmaske exportieren', command=save_mask, state='disabled')
    menu.add_separator()
    menu.add_command(label='Beenden', command=win.destroy)
    bar.add_cascade(label='Datei', menu=menu)
    win.config(menu=bar)
    win.mainloop()


if __name__ == '__main__':
    main()
