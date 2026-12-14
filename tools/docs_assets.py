"""Include only explicitly reviewed downloads; never copy the hardware tree."""
import logging
from pathlib import Path
from mkdocs.structure.files import File

_preview = False

def on_startup(command, **kwargs):
    global _preview
    _preview = command == "serve"
    if _preview:
        logging.getLogger("mkdocs").info(
            "HTML preview: PDF generation disabled; PDF links serve the existing reference documents."
        )

DOWNLOADS = {
    "assets/downloads/EnvNode_I2C_Carrier_HalfSize_Jumper_Dokumentation_Rev0.1.pdf":
        "hardware/kicad/Modules/HalfSize/I2C Carrier HalfSize/EnvNode_I2C_Carrier_HalfSize_Jumper_Dokumentation_Rev0.1.pdf",
    "assets/downloads/EnvNode-LICENSE.txt": "LICENSE",
    "assets/images/oring-power/ORing-Power-testpoints.png":
        "images/oring-power/testpoints/ORing-Power-testpoints.png",
    "assets/downloads/EnvNode_Mini_Bestueckungs_und_Bringup_Rev0.8.pdf":
        "hardware/kicad/MainBoards/EnvNode Flex Duo/Documentation/EnvNode_Mini_Bestueckungs_und_Bringup_Rev0.8.pdf",
    "assets/downloads/EnvNode_Weather_Bestueckungs_und_Bringup_Rev0.2.pdf":
        "hardware/kicad/MainBoards/EnvNode Sense Uno/Documentation/EnvNode_Weather_Bestueckungs_und_Bringup_Rev0.2.pdf",
    "assets/downloads/ORing_Power_Bestueckungs_und_Bringup_Rev0.1.pdf":
        "hardware/kicad/Power/ORing Power/Documentation/ORing_Power_Bestueckungs_und_Bringup_Rev0.1.pdf",
    "assets/downloads/DuoRelay_Bestueckungs_und_Bringup_Rev0.3.pdf":
        "hardware/kicad/Modules/FullSize/DuoRelay/Documentation/DuoRelay_Bestueckungs_und_Bringup_Rev0.3.pdf",
    "assets/downloads/AnalogHydroPressure_Bestueckungs_und_Bringup_Rev0.5.pdf":
        "hardware/kicad/Modules/FullSize/AnalogHydroPressure/Documentation/AnalogHydroPressure_Bestueckungs_und_Bringup_Rev0.5.pdf",
    "assets/downloads/RainDetectorController_Bestueckungs_und_Bringup_Rev0.3.pdf":
        "hardware/kicad/Sensors/RainDetectorController/Documentation/RainDetectorController_Bestueckungs_und_Bringup_Rev0.3.pdf",
    "assets/downloads/RainDetectorHead_Bestueckungs_und_Bringup_Rev0.1.pdf":
        "hardware/kicad/Sensors/RainDetectorHead/Documentation/RainDetectorHead_Bestueckungs_und_Bringup_Rev0.1.pdf",
}


# Explicit historical archive; preserve original files and revision labels.
DOWNLOADS.update({
    "assets/downloads/old-revisions/ORing_Power_Rev0.1.1_Anleitung.pdf":
        "docs/pdf/reference/ORing_Power_Rev0.1.1_Anleitung.pdf",
    'assets/downloads/old-revisions/EnvNode_Mini_Bestueckungs_und_Bringup_Rev0.6.pdf':
        'hardware/kicad/MainBoards/EnvNode Flex Duo/Documentation/EnvNode_Mini_Bestueckungs_und_Bringup_Rev0.6.pdf',
    'assets/downloads/old-revisions/EnvNode_Mini_Bestueckungs_und_Bringup_Rev0.3.pdf':
        'hardware/kicad/MainBoards/EnvNode Flex Duo/Documentation/EnvNode_Mini_Bestueckungs_und_Bringup_Rev0.3.pdf',
    'assets/downloads/old-revisions/EnvNode_Mini_Bestueckungs_und_Bringup_Rev0.2.pdf':
        'hardware/kicad/MainBoards/EnvNode Flex Duo/Documentation/EnvNode_Mini_Bestueckungs_und_Bringup_Rev0.2.pdf',
    'assets/downloads/old-revisions/EnvNode_Weather_Bestueckungs_und_Bringup_Rev0.1.pdf':
        'hardware/kicad/MainBoards/EnvNode Sense Uno/Documentation/EnvNode_Weather_Bestueckungs_und_Bringup_Rev0.1.pdf',
    'assets/downloads/old-revisions/DuoRelay_Bestueckungs_und_Bringup_Rev0.2.pdf':
        'hardware/kicad/Modules/FullSize/DuoRelay/Documentation/DuoRelay_Bestueckungs_und_Bringup_Rev0.2.pdf',
    'assets/downloads/old-revisions/AnalogHydroPressure_Bestueckungs_und_Bringup_Rev0.4.pdf':
        'hardware/kicad/Modules/FullSize/AnalogHydroPressure/Documentation/AnalogHydroPressure_Bestueckungs_und_Bringup_Rev0.4.pdf',
    'assets/downloads/old-revisions/EnvNode_Mainboard_Bestueckungs_und_Bringup_Rev0.1.pdf':
        'hardware/kicad/Revision-0.1/MainBoards/EnvNode/Documentation/EnvNode_Mainboard_Bestueckungs_und_Bringup_Rev0.1.pdf',
    'assets/downloads/old-revisions/RainDetector_Bestueckungs_und_Bringup_Rev0.2.pdf':
        'hardware/kicad/Sensors/Raindetector/Documentation/RainDetector_Bestueckungs_und_Bringup_Rev0.2.pdf',
    'assets/downloads/old-revisions/RainDetector_Bestueckungs_und_Bringup_Rev1.pdf':
        'hardware/kicad/Sensors/Raindetector/Documentation/RainDetector_Bestueckungs_und_Bringup_Rev1.pdf',
})


# Current PCB patch names for public downloads. Keep the existing URLs available
# for bookmarks; both names serve the same reviewed guide (ORing: base + supplement).
for _base, _patch in (
    ("EnvNode_Mini_Bestueckungs_und_Bringup_Rev0.8.pdf",
     "EnvNode_Mini_Bestueckungs_und_Bringup_Rev0.8.1.pdf"),
    ("EnvNode_Weather_Bestueckungs_und_Bringup_Rev0.2.pdf",
     "EnvNode_Weather_Bestueckungs_und_Bringup_Rev0.2.1.pdf"),
    ("ORing_Power_Bestueckungs_und_Bringup_Rev0.1.pdf",
     "ORing_Power_Bestueckungs_und_Bringup_Rev0.1.1.pdf"),
):
    DOWNLOADS[f"assets/downloads/{_patch}"] = DOWNLOADS[f"assets/downloads/{_base}"]


# Shared, reviewed Mini reference views also used by the Weather guide.
for _ref in ("ADC1", "J5"):
    for _view in ("oblique", "top"):
        _name = f"{_ref}-{_view}-annotated.png"
        DOWNLOADS[f"assets/images/connectors/{_name}"] = f"images/envnode-mini/connectors/{_name}"

# Preserve the earlier Rev.0.6 download URL as an alias of the current source-built guide.
GENERATED_PDF_ALIASES = {
    "assets/downloads/AnalogHydroPressure_Bestueckungs_und_Bringup_Rev0.6.pdf":
        "assets/downloads/AnalogHydroPressure_Rev0.6_Anleitung.pdf",
}

def pdf_documents(config):
    """An explicit manifest selects current and archived guides; never sort revisions."""
    import yaml
    root = Path(config.config_file_path).resolve().parent
    documents = yaml.safe_load((root / "docs/pdf/documents.yml").read_text())
    sources, targets = set(), set()
    for document in documents:
        source, target = document["source"], document["target"]
        if source in sources or target in targets:
            raise ValueError("Duplicate PDF source or destination")
        if not target.startswith("assets/downloads/") or not target.endswith("_Anleitung.pdf"):
            raise ValueError(f"Invalid PDF destination: {target}")
        inputs = [(root / "docs/site", source), (root, document["images"])]
        if document.get("original"):
            inputs.append((root, document["original"]))
        for base, relative in inputs:
            path = (base / relative).resolve()
            if not path.is_relative_to(base.resolve()) or not path.exists():
                raise ValueError(f"Missing or invalid PDF input: {relative}")
        sources.add(source)
        targets.add(target)
    return documents


def on_files(files, config, **kwargs):
    for document in pdf_documents(config):
        if files.get_file_from_path(document["target"]):
            raise ValueError(f"Duplicate generated PDF: {document['target']}")
        # Serve usable reference PDFs locally; production builds replace placeholders
        # with newly rendered PDFs and still fail if rendering fails.
        content = b""
        if _preview:
            reference = document.get("preview") or document.get("original")
            if not reference:
                raise ValueError(f"No preview PDF configured: {document['source']}")
            reference_path = (Path(config.config_file_path).resolve().parent / reference).resolve()
            root = Path(config.config_file_path).resolve().parent
            if not reference_path.is_relative_to(root) or not reference_path.is_file():
                raise FileNotFoundError(f"Build production PDFs before preview: {reference}")
            content = reference_path.read_bytes()
        files.append(File.generated(config, document["target"], content=content))
    root = Path(config.config_file_path).resolve().parent
    for alias, canonical in GENERATED_PDF_ALIASES.items():
        document = next(d for d in pdf_documents(config) if d["target"] == canonical)
        content = (root / document["preview"]).read_bytes() if _preview else b""
        files.append(File.generated(config, alias, content=content))
    for target, source in DOWNLOADS.items():
        path = root / source
        if not path.is_file():
            raise FileNotFoundError(f"Approved documentation download missing: {source}")
        if files.get_file_from_path(target):
            raise ValueError(f"Duplicate documentation asset: {target}")
        files.append(File.generated(config, target, content=path.read_bytes()))
    return files


def write_redirects(config):
    """Keep moved public URLs working without duplicate Markdown/search pages."""
    import html
    import json
    import posixpath
    from urllib.parse import urljoin
    import yaml

    root = Path(config.config_file_path).resolve().parent
    site = Path(config.site_dir).resolve()
    redirects = yaml.safe_load((root / "docs/redirects.yml").read_text()) or {}
    for old, new in redirects.items():
        if not old.endswith("/") or not new.endswith("/") or old == new:
            raise ValueError(f"Invalid documentation redirect: {old} -> {new}")
        output = (site / old / "index.html").resolve()
        target = (site / new / "index.html").resolve()
        if not output.is_relative_to(site) or not target.is_relative_to(site):
            raise ValueError("Documentation redirect must stay within the site")
        marker = "<!-- EnvNode documentation redirect -->"
        if (output.exists() and marker not in output.read_text()) or not target.is_file():
            raise ValueError(f"Redirect collision or missing target: {old} -> {new}")
        relative = posixpath.relpath(new.rstrip("/"), old.rstrip("/")) + "/"
        escaped = html.escape(relative, quote=True)
        canonical = html.escape(urljoin(config.site_url, new), quote=True)
        script = ("const target = new URL(" + json.dumps(relative) + ", location.href);"
                  "target.search = location.search; target.hash = location.hash;"
                  "location.replace(target.href);")
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_text(
            '<!doctype html>' + marker + '<html lang="de"><head><meta charset="utf-8">'
            '<meta name="robots" content="noindex">'
            '<title>Dokumentation verschoben</title>'
            '<link rel="canonical" href="' + canonical + '">'
            '<meta http-equiv="refresh" content="0; url=' + escaped + '">'
            '<script>' + script + '</script></head><body>'
            '<p>Diese Anleitung findest du unter <a href="' + escaped + '">'
            'der neuen Adresse</a>.</p></body></html>'
        )


# Reserved downloads are replaced after HTML generation. Any PDF error prevents
# a successful build and therefore prevents deployment of incomplete artifacts.
def on_post_build(config, **kwargs):
    write_redirects(config)
    if _preview:
        return
    import importlib.util
    root = Path(config.config_file_path).resolve().parent
    spec = importlib.util.spec_from_file_location("envnode_docs_pdf", root / "tools/docs_pdf.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    module.render_all(config, pdf_documents(config))
    for alias, canonical in GENERATED_PDF_ALIASES.items():
        destination = Path(config["site_dir"]) / alias
        destination.parent.mkdir(parents=True, exist_ok=True)
        destination.write_bytes((Path(config["site_dir"]) / canonical).read_bytes())
# Current mechanical RainDetector revisions; historical downloads remain available.
for _name, _rev in (("Head", "0.2"), ("Controller", "0.4")):
    _pdf = f"RainDetector{_name}_Bestueckungs_und_Bringup_Rev{_rev}.pdf"
    DOWNLOADS[f"assets/downloads/{_pdf}"] = f"hardware/kicad/Sensors/RainDetector{_name}/Documentation/{_pdf}"
    for _view in ("top", "bottom"):
        _img = f"RainDetector{_name}-Rev{_rev}-{_view}.png"
        DOWNLOADS[f"assets/images/rain-detector/{_img}"] = f"images/rain-detector/{_img}"
