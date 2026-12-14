# EnvNode: see repository LICENSE.
"""Bound the Arduino ESP32 2.x multipart wait in a build-local source copy."""
from pathlib import Path

Import("env")

def bounded_parser(env, node):
    source = Path(node.srcnode().get_abspath())
    if source.parts[-3:] != ("WebServer", "src", "Parsing.cpp"):
        return node
    text = source.read_text()
    start = text.index("int WebServer::_uploadReadByte(WiFiClient& client) {")
    end = text.index("\n}", start) + 2
    if "while(!client.available() && client.connected())" not in text[start:end]:
        raise RuntimeError("Review multipart idle timeout for the new WebServer version")
    reader = Path(env.subst("$PROJECT_DIR")) / "lib/EnvNodeWeb/include/UploadByteReader.h"
    replacement = f'''// EnvNode modification: abort idle multipart reads, keep SDK abort callback.
#include "{reader.as_posix()}"
int WebServer::_uploadReadByte(WiFiClient& client) {{
  return EnvNode::readUploadByte(client);
}}'''
    output = Path(env.subst("$BUILD_DIR")) / "generated/BoundedParsing.cpp"
    output.parent.mkdir(parents=True, exist_ok=True)
    patched = text[:start] + replacement + text[end:]
    if not output.exists() or output.read_text() != patched:
        output.write_text(patched)
    return env.File(str(output))

env.AddBuildMiddleware(bounded_parser, "*Parsing.cpp")
