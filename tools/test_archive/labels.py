# EnvNode: see repository LICENSE.
from io import BytesIO

from reportlab.graphics import renderPDF
from reportlab.graphics.barcode.qr import QrCodeWidget
from reportlab.graphics.shapes import Drawing
from reportlab.lib.pagesizes import A4
from reportlab.lib.units import mm
from reportlab.pdfgen.canvas import Canvas


def label_pdf(entries, single=False):
    width, height = 66 * mm, 34 * mm
    page_size = (width, height) if single else A4
    columns, rows = (1, 1) if single else (3, 8)
    left = (page_size[0] - columns * width) / 2
    top = (page_size[1] + rows * height) / 2
    output = BytesIO()
    canvas = Canvas(output, pagesize=page_size)
    canvas.setTitle("EnvNode Platinenetiketten")
    capacity = columns * rows
    for index, (uuid, url) in enumerate(entries):
        if index and index % capacity == 0:
            canvas.showPage()
        row, col = divmod(index % capacity, columns)
        x, y = left + col * width, top - (row + 1) * height
        canvas.saveState()
        canvas.translate(x, y)
        if not single:
            canvas.setStrokeGray(.7)
            canvas.setLineWidth(.3)
            canvas.rect(0, 0, width, height)
        size = 29 * mm
        qr = QrCodeWidget(url, barLevel="M", barWidth=size, barHeight=size)
        drawing = Drawing(size, size)
        drawing.add(qr)
        renderPDF.draw(drawing, canvas, 1.5 * mm, (height - size) / 2)
        canvas.setFont("Helvetica-Bold", 10)
        canvas.drawString(32 * mm, 21 * mm, "EnvNode")
        canvas.setFont("Helvetica", 7)
        canvas.drawString(32 * mm, 16 * mm, "Platinenhistorie")
        canvas.setFont("Courier", 6.5)
        canvas.drawString(32 * mm, 11 * mm, uuid[:18])
        canvas.drawString(32 * mm, 8 * mm, uuid[18:])
        canvas.restoreState()
    canvas.save()
    return output.getvalue()
