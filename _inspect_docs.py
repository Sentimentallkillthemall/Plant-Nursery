import zipfile
from docx import Document
from docx.oxml.ns import qn

SRC = r"D:\VS Code\Projects\Plant Nursery\Пояснительная_записка_питомник.docx"
DST = r"D:\БГУИР\ПнаЯВУ\Курсовая\Курсовая основная.docx"

def inspect(path, label):
    print("="*80)
    print(label, path)
    z = zipfile.ZipFile(path)
    print("ZIP parts:")
    for n in z.namelist():
        print("  ", n)
    doc = Document(path)
    print(f"paragraphs={len(doc.paragraphs)} tables={len(doc.tables)} sections={len(doc.sections)} inline_shapes={len(doc.inline_shapes)}")
    for i, s in enumerate(doc.sections):
        print(f" section[{i}] w={s.page_width} h={s.page_height} top={s.top_margin} bottom={s.bottom_margin} left={s.left_margin} right={s.right_margin} header_dist={s.header_distance} footer_dist={s.footer_distance} start={s.start_type}")
        # header/footer content
        for kind in ("header", "footer"):
            part = getattr(s, kind)
            txt = " | ".join(p.text for p in part.paragraphs if p.text.strip())
            print(f"   {kind}: paras={len(part.paragraphs)} tables={len(part.tables)} text={txt[:200]!r} is_linked={part.is_linked_to_previous}")
    body = doc.element.body
    # iterate top-level elements with page break tracking
    page = 1
    idx = 0
    for child in body.iterchildren():
        tag = child.tag.split('}')[-1]
        if tag == 'p':
            # text
            texts = []
            has_page_break = False
            has_rendered_break = False
            has_section_break = False
            for el in child.iter():
                t = el.tag.split('}')[-1]
                if t == 't' and el.text:
                    texts.append(el.text)
                elif t == 'br':
                    if el.get(qn('w:type')) == 'page':
                        has_page_break = True
                elif t == 'lastRenderedPageBreak':
                    has_rendered_break = True
                elif t == 'sectPr':
                    has_section_break = True
            text = "".join(texts).strip()
            style = ""
            pPr = child.find(qn('w:pPr'))
            if pPr is not None:
                ps = pPr.find(qn('w:pStyle'))
                if ps is not None:
                    style = ps.get(qn('w:val')) or ""
            print(f"[{idx}] p page~{page} style={style!r} pb={has_page_break} lrb={has_rendered_break} sect={has_section_break} text={text[:120]!r}")
            if has_page_break:
                page += 1
            if has_rendered_break:
                page += 1
        elif tag == 'tbl':
            # first cell texts
            cells = []
            for tc in child.iter(qn('w:tc')):
                t = "".join(n.text for n in tc.iter(qn('w:t')) if n.text).strip()
                cells.append(t[:40])
                if len(cells) >= 6:
                    break
            print(f"[{idx}] TABLE page~{page} cells={cells}")
        elif tag == 'sectPr':
            print(f"[{idx}] sectPr (final)")
        else:
            print(f"[{idx}] {tag}")
        idx += 1
    print(f"total top-level={idx} approx pages by breaks={page}")

inspect(SRC, "SOURCE (pitomnik)")
inspect(DST, "MAIN (kursovaya)")
