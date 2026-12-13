"""Bounded, opt-in XML print markup. No external resources or HTML execution."""
from dataclasses import dataclass, replace
from xml.etree import ElementTree as ET
import re

@dataclass(frozen=True)
class Style:
    bold: bool = False
    italic: bool = False
    underline: bool = False
    strike: bool = False
    script: int = 0  # -1 subscript, +1 superscript
    color: int = 0  # Win32 COLORREF (0x00BBGGRR)

COLORS = {'black':'000000','red':'FF0000','green':'008000','blue':'0000FF',
          'yellow':'FFFF00','cyan':'00FFFF','magenta':'FF00FF','white':'FFFFFF',
          'gray':'808080','orange':'FFA500','purple':'800080'}

def colorref(value):
    rgb = COLORS.get(value.lower(), value.removeprefix('#'))
    if not re.fullmatch(r'[0-9a-fA-F]{6}', rgb):
        raise ValueError('invalid color: use #RRGGBB or a named color')
    r,g,b = (int(rgb[i:i+2],16) for i in (0,2,4))
    return r | g << 8 | b << 16

def parse(data):
    """Return (text, Style) runs; newline and formfeed are layout controls."""
    if not 0 < len(data) <= 1024*1024:
        raise ValueError('invalid rich document size')
    text = data.decode('utf-8', 'strict')
    if '<!' in text or '<?' in text or '\x00' in text:
        raise ValueError('DTD, processing instructions and NUL are not allowed')
    try:
        root = ET.fromstring(text)
    except ET.ParseError as exc:
        raise ValueError('invalid print markup') from exc
    if root.tag != 'print' or root.attrib:
        raise ValueError('expected <print> root')
    out = []
    count = 0
    def emit(s, style):
        if s:
            out.append((s, style))
            if len(out)>32768: raise ValueError('too many styled runs')
    def walk(el, style, depth):
        nonlocal count
        count += 1
        if depth > 64 or count > 32768: raise ValueError('print markup too complex')
        tag=el.tag
        if tag in ('b','i','u','s','sub','sup'):
            if el.attrib: raise ValueError('unexpected attributes')
            if tag in ('sub','sup'): style=replace(style,script=1 if tag=='sup' else -1)
            else: style=replace(style, **{ {'b':'bold','i':'italic','u':'underline','s':'strike'}[tag]:True })
        elif tag=='color':
            if set(el.attrib)!={'value'}: raise ValueError('color requires value')
            style=replace(style,color=colorref(el.attrib['value']))
        elif tag in ('br','page'):
            if el.attrib or len(el) or el.text: raise ValueError('layout control must be empty')
            emit('\n' if tag=='br' else '\f',style);return
        elif tag!='print' or depth:
            raise ValueError('unknown print element: '+str(tag))
        emit(el.text,style)
        for child in el:
            walk(child,style,depth+1)
            emit(child.tail,style)
    walk(root,Style(),0)
    return out
