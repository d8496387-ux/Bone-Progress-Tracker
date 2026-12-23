"""Geometry Dash Windows/Linux save and inner-level codec with size limits."""
from __future__ import annotations

import base64
import zlib
from collections.abc import Iterable

XOR_KEY = 0x0B
MAX_COMPRESSED_BYTES = 256 * 1024 * 1024
MAX_DECOMPRESSED_BYTES = 512 * 1024 * 1024


class CryptoError(ValueError):
    """Raised when a save or level string cannot be decoded safely."""


def xor_bytes(data: bytes, key: int = XOR_KEY) -> bytes:
    if not 0 <= key <= 0xFF:
        raise ValueError("La clave XOR debe estar entre 0 y 255.")
    return bytes(value ^ key for value in data)


def _b64decode_urlsafe(data: bytes) -> bytes:
    compact = b"".join(data.split())
    if len(compact) > MAX_COMPRESSED_BYTES * 2:
        raise CryptoError("El contenido Base64 supera el límite de tamaño permitido.")
    compact += b"=" * ((-len(compact)) % 4)
    try:
        decoded = base64.b64decode(compact, altchars=b"-_", validate=True)
    except Exception as exc:
        raise CryptoError("El contenido Base64 URL-safe está dañado.") from exc
    if len(decoded) > MAX_COMPRESSED_BYTES:
        raise CryptoError("El bloque comprimido supera el límite de tamaño permitido.")
    return decoded


def _decompress_limited(payload: bytes, wbits: int) -> bytes:
    decoder = zlib.decompressobj(wbits)
    output = bytearray()
    cursor = 0
    chunk_size = 1024 * 1024
    while cursor < len(payload):
        chunk = payload[cursor:cursor + chunk_size]
        cursor += len(chunk)
        while chunk:
            remaining = MAX_DECOMPRESSED_BYTES - len(output)
            piece = decoder.decompress(chunk, remaining + 1)
            output.extend(piece)
            if len(output) > MAX_DECOMPRESSED_BYTES:
                raise CryptoError("El contenido descomprimido supera 512 MiB; se abortó por seguridad.")
            chunk = decoder.unconsumed_tail
    remaining = MAX_DECOMPRESSED_BYTES - len(output)
    output.extend(decoder.flush(remaining + 1))
    if len(output) > MAX_DECOMPRESSED_BYTES:
        raise CryptoError("El contenido descomprimido supera 512 MiB; se abortó por seguridad.")
    if not decoder.eof:
        raise zlib.error("flujo comprimido incompleto")
    return bytes(output)


def _inflate_candidates(payload: bytes) -> Iterable[tuple[str, bytes]]:
    for name, wbits in (("gzip-or-zlib", zlib.MAX_WBITS | 32),
                        ("gzip", zlib.MAX_WBITS | 16),
                        ("zlib", zlib.MAX_WBITS),
                        ("raw-deflate", -zlib.MAX_WBITS)):
        try:
            yield name, _decompress_limited(payload, wbits)
        except CryptoError:
            raise
        except (zlib.error, ValueError):
            continue
    # Legacy GD gzip header followed by raw DEFLATE and an 8-byte trailer.
    if len(payload) > 18 and payload[:2] == b"\x1f\x8b":
        try:
            yield "gzip-header-plus-raw-deflate", _decompress_limited(payload[10:-8], -zlib.MAX_WBITS)
        except CryptoError:
            raise
        except (zlib.error, ValueError):
            pass


def _inflate(payload: bytes, description: str) -> bytes:
    for _codec, decoded in _inflate_candidates(payload):
        return decoded
    raise CryptoError(f"No se pudo descomprimir {description} (gzip/zlib/deflate).")


def decrypt_save(data: bytes) -> bytes:
    if not data:
        raise CryptoError("El archivo .dat está vacío.")
    if len(data) > MAX_COMPRESSED_BYTES * 2:
        raise CryptoError("El archivo .dat supera el límite de tamaño permitido.")
    decoded_b64 = _b64decode_urlsafe(xor_bytes(data, XOR_KEY))
    xml_data = _inflate(decoded_b64, "CCLocalLevels.dat")
    stripped = xml_data.lstrip()
    if not (stripped.startswith(b"<?xml") or b"<plist" in stripped[:512]):
        raise CryptoError("El resultado no parece un plist XML de Geometry Dash; puede ser macOS o un archivo incompatible.")
    return xml_data


def encrypt_save(xml_data: bytes) -> bytes:
    if len(xml_data) > MAX_DECOMPRESSED_BYTES:
        raise CryptoError("El XML supera el límite de tamaño permitido.")
    if not xml_data.lstrip().startswith((b"<?xml", b"<plist")):
        raise CryptoError("Se rechazó empaquetar un contenido que no parece XML plist.")
    compressed = zlib.compressobj(level=9, wbits=zlib.MAX_WBITS | 16)
    packed = compressed.compress(xml_data) + compressed.flush()
    return xor_bytes(base64.urlsafe_b64encode(packed), XOR_KEY)


def decode_level_string(encoded_level: str) -> str:
    try:
        raw = encoded_level.strip().encode("ascii")
    except UnicodeEncodeError as exc:
        raise CryptoError("La cadena k4 contiene caracteres no ASCII.") from exc
    compressed = _b64decode_urlsafe(raw)
    try:
        decoded = _inflate(compressed, "la cadena interna k4")
        return decoded.decode("utf-8")
    except UnicodeDecodeError as exc:
        raise CryptoError("La cadena k4 descomprimida no es UTF-8 válido.") from exc


def encode_level_string(level_string: str) -> str:
    compressed = zlib.compressobj(level=9, wbits=zlib.MAX_WBITS | 16)
    payload = compressed.compress(level_string.encode("utf-8")) + compressed.flush()
    return base64.urlsafe_b64encode(payload).decode("ascii")
