#!/usr/bin/env python3
"""One-page install instruction (PDF) for the unsigned RADAR installer. Output: docs/RADAR-install.pdf"""
import os, sys
from reportlab.lib.pagesizes import A4
from reportlab.pdfgen import canvas
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.styles import ParagraphStyle
from reportlab.platypus import Paragraph
from reportlab.lib.colors import HexColor

FD = "/usr/share/fonts/truetype/dejavu/"
for n, f in [("S", "DejaVuSerif.ttf"), ("S-B", "DejaVuSerif-Bold.ttf"), ("S-I", "DejaVuSerif-Italic.ttf"), ("S-BI", "DejaVuSerif-BoldItalic.ttf")]:
    pdfmetrics.registerFont(TTFont(n, FD + f))
pdfmetrics.registerFontFamily("S", normal="S", bold="S-B", italic="S-I", boldItalic="S-BI")

PAPER, INK, GREY, RED = HexColor("#ece6d2"), HexColor("#1d1b18"), HexColor("#5f5a50"), HexColor("#c8372d")
W, H = A4
out = os.path.join(os.path.dirname(__file__), "..", "docs", "RADAR-install.pdf")
c = canvas.Canvas(out, pagesize=A4)
c.setTitle("RADAR - как открыть установщик на Mac"); c.setAuthor("ferluht")

def style(size=9.6, lead=None, font="S", color=INK, **kw):
    return ParagraphStyle("x", fontName=font, fontSize=size, leading=lead or size * 1.38, textColor=color, **kw)
def btn(t): return f'<font name="S-B" backColor="#d8d0b4">&nbsp;{t}&nbsp;</font>'
def para(text, x, y, w, st):
    p = Paragraph(text, st); _, h = p.wrap(w, 1000); p.drawOn(c, x, y - h); return h

c.setFillColor(PAPER); c.rect(0, 0, W, H, fill=1, stroke=0)
c.setStrokeColor(INK); c.setLineWidth(1.2); c.rect(26, 26, W - 52, H - 52)
c.setLineWidth(0.4); c.rect(31, 31, W - 62, H - 62)

M = 52
# title
c.setFillColor(INK); c.setFont("S-B", 40); c.drawString(M, H - 92, "RADAR")
c.setFillColor(RED); st = c.beginPath()
import math
cx, cy = M + pdfmetrics.stringWidth('RADAR', 'S-B', 40) + 18, H - 80
pts = [(cx + (11 if i % 2 == 0 else 4.4) * math.cos(-math.pi / 2 + i * math.pi / 5), cy + (11 if i % 2 == 0 else 4.4) * math.sin(math.pi / 2 - i * math.pi / 5)) for i in range(10)]
st.moveTo(*pts[0]); [st.lineTo(*p) for p in pts[1:]]; st.close(); c.drawPath(st, fill=1, stroke=0)
c.setFillColor(INK); c.setFont("S-I", 10.5)
c.drawString(M, H - 114, "Свёрточный ревербератор на основе импульсной характеристики системы ПРО А-35")
c.setFont("S-B", 15); c.drawString(M, H - 142, "Как открыть установщик")
c.setStrokeColor(INK); c.setLineWidth(0.8); c.line(M, H - 150, W - M, H - 150)

y = H - 168
y -= para("Установщик <b>не подписан Apple</b>, поэтому macOS при первом запуске скажет, что не может его проверить. "
          "Это нормально: нужно <b>один раз</b> подтвердить запуск вручную. "
          "Версию macOS видно в меню Apple (яблоко слева вверху) → «Об этом Mac».", M, y, W - 2 * M, style(11.5)) + 26

def section(y0, title, steps, note=None):
    c.setFillColor(INK); c.setFont("S-B", 14); c.drawString(M, y0, title)
    c.setStrokeColor(INK); c.setLineWidth(0.6); c.line(M, y0 - 7, W - M, y0 - 7)
    y = y0 - 24
    for i, t in enumerate(steps, 1):
        c.setStrokeColor(INK); c.setLineWidth(1); c.circle(M + 9, y - 9, 9)
        c.setFillColor(INK); c.setFont("S-B", 10.5); c.drawCentredString(M + 9, y - 12.6, str(i))
        h = para(t, M + 30, y, W - 2 * M - 30, style(11.5))
        y -= max(h, 20) + 9
    if note:
        y -= para('<font color="#5f5a50"><i>' + note + '</i></font>', M + 30, y + 2, W - 2 * M - 30, style(9.6)) + 6
    return y

y = section(y, "macOS 15 (Sequoia) и новее", [
    "Дважды щёлкните по файлу <b>RADAR-installer.pkg</b>.",
    f"В окне «Не открыто» нажмите {btn('Готово')}. Кнопку {btn('В Корзину')} <b>не нажимайте</b>.",
    "Откройте <b>Системные настройки → Конфиденциальность и безопасность</b>.",
    f"Прокрутите вниз до раздела <b>«Безопасность»</b>: там будет строка про RADAR-installer.pkg. Нажмите {btn('Всё равно открыть')}.",
    "Введите пароль от Mac (или приложите палец).",
    f"В последнем окне нажмите {btn('Открыть')}. Запустится установщик.",
], "Если кнопки «Всё равно открыть» нет: откройте установщик двойным кликом ещё раз и сразу зайдите в настройки. Кнопка живёт около часа после попытки запуска.")
y -= 16
y = section(y, "macOS 14 и старше", [
    "Не двигайте файл. Щёлкните по <b>RADAR-installer.pkg</b> <b>правой кнопкой</b> мыши (или Control + клик).",
    f"В меню выберите {btn('Открыть')}.",
    f"В окне предупреждения нажмите {btn('Открыть')}. Запустится установщик.",
], "Если в меню правого клика нет пункта «Открыть»: откройте файл двойным кликом, закройте окно кнопкой «OK» и повторите шаги 1–3.")
y -= 10
c.setStrokeColor(INK); c.setLineWidth(0.5); c.line(M, y, W - M, y)
para("Подтверждение нужно только один раз: дальше установка идёт обычными кнопками «Продолжить» и «Установить».", M, y - 8, W - 2 * M, style(10, font="S-I"))
print("bottom y =", round(y), file=sys.stderr)
c.showPage(); c.save()
print(os.path.abspath(out))
