import zipfile
from docx import Document
from docx.oxml.ns import qn

SRC = r"D:\VS Code\Projects\Plant Nursery\Пояснительная_записка_питомник.docx"
DST = r"D:\БГУИР\ПнаЯВУ\Курсовая\Курсовая основная.docx"
OUT = r"D:\VS Code\Projects\Plant Nursery\_inspect2_out.txt"

lines = []
def log(s=""):
    lines.append(str(s))

def inspect(path, label, max_idx=220):
    log("="*80)
    log(label + " " + path)
    z = zipfile.ZipFile(path)
    log("ZIP parts:")
    for n in z.namelist():
        log("  " + n)
    doc = Document(path)
    log(f"paragraphs={len(doc.paragraphs)} tables={len(doc.tables)} sections={len(doc.sections)} inline_shapes={len(doc.inline_shapes)}")
    for i, s in enumerate(doc.sections):
        log(f" section[{i}] w={s.page_width} h={s.page_height} top={s.top_margin} bottom={s.bottom_margin} left={s.left_margin} right={s.right_margin} header_dist={s.header_distance} footer_dist={s.footer_distance} start={s.start_type}")
        for kind in ("header", "footer", "first_page_header", "first_page_footer", "even_page_header", "even_page_footer"):
            try:
                part = getattr(s, kind)
            except Exception as e:
                log(f"   {kind}: ERR {e}")
                continue
            txt = " | ".join(p.text for p in part.paragraphs if p.text.strip())
            # also check for PAGE field
            has_page_field = False
            for el in part.element.iter():
                if el.tag.endswith('instrText') and el.text and 'PAGE' in el.text:
                    has_page_field = True
            log(f"   {kind}: paras={len(part.paragraphs)} tables={len(part.tables)} text={txt[:200]!r} linked={part.is_linked_to_previous} pagefield={has_page_field}")
    # styles list
    log("STYLES:")
    for st in doc.styles:
        log(f"  style id={st.style_id!r} name={st.name!r} type={st.type}")
    body = doc.element.body
    page = 1
    idx = 0
    for child in body.iterchildren():
        if idx > max_idx:
            break
        tag = child.tag.split('}')[-1]
        if tag == 'p':
            texts = []
            has_page_break = False
            has_rendered_break = False
            has_section_break = False
            has_page_before = False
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
                elif t == 'pageBreakBefore':
                    has_page_before = True
            text = "".join(texts).strip()
            style = ""
            pPr = child.find(qn('w:pPr'))
            if pPr is not None:
                ps = pPr.find(qn('w:pStyle'))
                if ps is not None:
                    style = ps.get(qn('w:val')) or ""
                if pPr.find(qn('w:pageBreakBefore')) is not None:
                    has_page_before = True
            log(f"[{idx}] p page~{page} style={style!r} pb={has_page_break} lrb={has_rendered_break} sect={has_section_break} pbb={has_page_before} text={text[:160]!r}")
            if has_page_break:
                page += 1
            if has_rendered_break:
                page += 1
            if has_page_before:
                page += 1
        elif tag == 'tbl':
            cells = []
            for tc in child.iter(qn('w:tc')):
                t = "".join(n.text for n in tc.iter(qn('w:t')) if n.text).strip()
                cells.append(t[:50])
                if len(cells) >= 8:
                    break
            log(f"[{idx}] TABLE page~{page} cells={cells}")
        elif tag == 'sectPr':
            log(f"[{idx}] sectPr (final)")
        else:
            log(f"[{idx}] {tag}")
        idx += 1
    log(f"shown up to idx={idx} approx page={page}")

inspect(SRC, "SOURCE (pitomnik)", max_idx=260)
inspect(DST, "MAIN (kursovaya)", max_idx=120)

with open(OUT, "w", encoding="utf-8") as f:
    f.write("\n".join(lines))
print("written", OUT, len(lines))
