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
c.setTitle("RADAR - установка на Mac"); c.setAuthor("ferluht")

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
c.setFont("S-B", 15); c.drawString(M, H - 142, "Установка на Mac")
c.setStrokeColor(INK); c.setLineWidth(0.8); c.line(M, H - 150, W - M, H - 150)

y = H - 164
y -= para("Установщик <b>не подписан Apple</b>, поэтому macOS при первом запуске скажет, что не может его проверить. "
          "Это нормально: нужно один раз подтвердить запуск вручную. Подходит macOS 11 и новее, Apple Silicon и Intel. "
          "Версию видно в меню Apple (яблоко слева вверху) → «Об этом Mac».", M, y, W - 2 * M, style(9.6)) + 20

# two columns
colw = (W - 2 * M - 22) / 2
def column(x, y0, title, steps):
    c.setFillColor(INK); c.setFont("S-B", 11.5); c.drawString(x, y0, title)
    c.setLineWidth(0.5); c.line(x, y0 - 5, x + colw, y0 - 5)
    y = y0 - 16
    for i, s in enumerate(steps, 1):
        c.setStrokeColor(INK); c.setLineWidth(0.9); c.circle(x + 7, y - 7.5, 7)
        c.setFillColor(INK); c.setFont("S-B", 8.6); c.drawCentredString(x + 7, y - 10.4, str(i))
        h = para(s, x + 20, y, colw - 20, style(9.4))
        y -= max(h, 15) + 5
    return y
a = column(M, y, "macOS 15 (Sequoia) и новее", [
    f"Дважды щёлкните по файле <b>RADAR-installer.pkg</b>.".replace("файле", "файлу"),
    f"В окне «Не открыто» нажмите {btn('Готово')}. {btn('В Корзину')} не нажимайте.",
    f"Откройте <b>Системные настройки → Конфиденциальность и безопасность</b>.",
    f"Прокрутите вниз до раздела <b>«Безопасность»</b>: там строка про RADAR-installer.pkg. Нажмите {btn('Всё равно открыть')}.",
    f"Введите пароль от Mac (или приложите палец).",
    f"В последнем окне нажмите {btn('Открыть')}. Запустится установщик.",
])
b = column(M + colw + 22, y, "macOS 14 и старше", [
    f"Не двигайте файл. Щёлкните по <b>RADAR-installer.pkg</b> <b>правой кнопкой</b> (или Control + клик).",
    f"Выберите {btn('Открыть')}.",
    f"В окне предупреждения нажмите {btn('Открыть')}. Запустится установщик.",
])
y = min(a, b)
y -= para('<font color="#5f5a50"><i>Если в меню правого клика нет «Открыть»: откройте файл двойным кликом, закройте окно кнопкой «OK» и повторите шаги 1–3. '
          'Подтверждение нужно один раз.</i></font>', M + colw + 22, b - 4, colw, style(8.6)) * 0

# further steps
y -= 4
c.setStrokeColor(INK); c.setLineWidth(0.8); c.line(M, y, W - M, y)
c.setFillColor(INK); c.setFont("S-B", 14); c.drawString(M, y - 18, "Дальше")
y -= 30
items = [
    ("Установка", f"{btn('Продолжить')} → {btn('Настроить')} → отметьте <b>VST3</b> (Ableton, Reaper, Bitwig, FL Studio…) и/или <b>Audio Unit</b> (Logic, GarageBand) → {btn('Установить')} → пароль Mac."),
    ("Запуск", "Полностью закройте DAW (Cmd + Q) и откройте снова. <b>Ableton Live:</b> Настройки → Plug-ins → включите «Use VST3 Plug-In System Folders» и/или «Use Audio Units» → <b>Rescan</b>. Плагин: Plug-ins → RADAR. <b>Logic:</b> Audio FX → Audio Units → ferluht → RADAR (если не видно, перезагрузите Mac)."),
    ("Работа", "Вверху слева два названия: <b>Дубна</b> и <b>Наро-Фоминск</b>. Нажмите на название, чтобы выбрать импульс. Реверберация всегда 100% мокрая: ставьте RADAR на шину возврата (Return) и регулируйте уровень отправки."),
]
for t, s in items:
    c.setFillColor(INK); c.setFont("S-B", 10); c.drawString(M, y - 9, t)
    h = para(s, M + 74, y, W - 2 * M - 74, style(9.4))
    y -= max(h, 14) + 5

c.setStrokeColor(INK); c.setLineWidth(0.5); c.line(M, y, W - M, y)
y -= 12
c.setFillColor(INK); c.setFont("S-B", 10.5); c.drawString(M, y - 10, "Если что-то не получилось")
y -= 20
tips = [
    "Кнопки «Всё равно открыть» нет — откройте установщик ещё раз и сразу зайдите в настройки: кнопка живёт около часа после попытки запуска.",
    "Плагина нет в DAW — проверьте, что при установке отмечен нужный формат, и полностью перезапустите DAW (в Ableton нажмите Rescan, удерживая Option).",
    "DAW пишет «плагин повреждён» — в «Конфиденциальность и безопасность» поищите сообщение про RADAR с кнопкой «Разрешить», нажмите её и перезапустите DAW.",
    "Удалить: перетащите в Корзину <b>RADAR.vst3</b> из /Библиотеки/Audio/Plug-Ins/VST3 и <b>RADAR.component</b> из /Библиотеки/Audio/Plug-Ins/Components (корень диска, не домашняя папка).",
]
for t in tips:
    c.setFillColor(INK); c.circle(M + 3, y - 4.5, 1.5, fill=1, stroke=0)
    h = para(t, M + 12, y, W - 2 * M - 12, style(8.6)); y -= h + 3
print("bottom y =", round(y), file=sys.stderr)
c.showPage(); c.save()
print(os.path.abspath(out))
