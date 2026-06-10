import argparse
import hashlib
import json
import sys
from pathlib import Path

import cbor2
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey


# ============================================================
# TinyContainer constants
# ============================================================

TINY_PART_TAG = 6082514239057121876

METADATA_CONTAINER = 1
METADATA_ENDPOINTS = 2
METADATA_SECURITY = 3

CONTAINER_UID = 1
RUNTIME_TYPE = 2
SYSCALL_MASK = 3

ENDPOINT_ID = 1
PEER_TYPE = 2
PEER_UID = 3
PEER_ENDPOINT_ID = 4
DIRECTION = 5
AUTHORIZATION_CODE = 6

CLAIM_BITMASK = -65536
CLAIM_SHA256 = -65537
CLAIM_KEYID = -65538

RUNTIME_MAP = {
    "undefined": 0,
    "native": 1,
    "shell": 2,
    "bpf": 3,
    "wasm": 4,
    "javacard-applet": 5,
    "javascript": 6,
    "python": 7,
}

PEER_TYPE_MAP = {
    "container": 0,
    "local": 1,
    "remote": 2,
}

DIRECTION_MAP = {
    "in": 0,
    "out": 1,
    "both": 2,
}

FAKE_METADATA_CWT_SIZE = 111


# ============================================================
# Helper functions
# ============================================================

def sha256(data: bytes) -> bytes:
    return hashlib.sha256(data).digest()


def cbor_encode(obj) -> bytes:
    return cbor2.dumps(obj, canonical=True)


def tagged_cbor_encode(tag: int, obj) -> bytes:
    return cbor2.dumps(cbor2.CBORTag(tag, obj), canonical=True)


def load_text(path: Path) -> str:
    return path.read_text(encoding="utf-8").strip()


def load_bytes(path: Path) -> bytes:
    return path.read_bytes()


def clean_hex_string(value: str) -> str:
    return "".join(ch for ch in value.strip() if ch not in " \t\r\n").lower()


def hex_to_bytes(value: str) -> bytes:
    value = clean_hex_string(value)
    if value.startswith("0x"):
        value = value[2:]
    return bytes.fromhex(value)


def parse_runtime(value):
    if isinstance(value, int):
        return value
    if isinstance(value, str):
        key = value.strip().lower()
        if key in RUNTIME_MAP:
            return RUNTIME_MAP[key]
    raise ValueError(f"Invalid runtime_type: {value}")


def parse_peer_type(value):
    if isinstance(value, int):
        return value
    if isinstance(value, str):
        key = value.strip().lower()
        if key in PEER_TYPE_MAP:
            return PEER_TYPE_MAP[key]
    raise ValueError(f"Invalid peer_type: {value}")


def parse_direction(value):
    if isinstance(value, int):
        return value
    if isinstance(value, str):
        key = value.strip().lower()
        if key in DIRECTION_MAP:
            return DIRECTION_MAP[key]
    raise ValueError(f"Invalid direction: {value}")


def find_single_json_file(directory: Path) -> Path:
    json_files = sorted(directory.glob("*.json"))

    if not json_files:
        raise FileNotFoundError(f"No JSON configuration file found in: {directory}")

    if len(json_files) > 1:
        files = "\n".join(str(path) for path in json_files)
        raise ValueError(
            f"More than one JSON configuration file found in {directory}. "
            f"Please keep only one JSON file there.\nFound:\n{files}"
        )

    return json_files[0]


# ============================================================
# COSE / CWT helpers
# ============================================================

def build_sig_structure(payload: bytes) -> bytes:
    """
    Build the COSE Sig_structure for COSE_Sign1.

    Since protected headers and external_aad are empty:
    ["Signature1", h'', h'', payload]
    """
    return cbor_encode([
        "Signature1",
        b"",
        b"",
        payload
    ])


def sign_ed25519(private_key_bytes: bytes, data: bytes) -> bytes:
    """
    Sign data using a 32-byte Ed25519 private seed.
    """
    if len(private_key_bytes) != 32:
        raise ValueError(
            f"Ed25519 private key must be 32 bytes long (seed). Got {len(private_key_bytes)} bytes."
        )

    private_key = Ed25519PrivateKey.from_private_bytes(private_key_bytes)
    return private_key.sign(data)


def build_cose_sign1(payload: bytes, signature: bytes) -> bytes:
    """
    Build the compact untagged COSE_Sign1 structure:
    [ h'', {}, payload, signature ]
    """
    return cbor_encode([
        b"",
        {},
        payload,
        signature
    ])


def build_signed_cwt_from_claimset(claimset: dict, private_key_bytes: bytes) -> bytes:
    """
    Build a compact untagged CWT payload as used by the TinyContainer examples.

    Even though the CDDL allows tagged forms, the implementation expects a
    fixed-size metadata token of 111 bytes, which matches the compact
    untagged COSE_Sign1 representation.
    """
    payload = cbor_encode(claimset)
    sig_structure = build_sig_structure(payload)
    signature = sign_ed25519(private_key_bytes, sig_structure)
    return build_cose_sign1(payload, signature)


# ============================================================
# TinyContainer object builders
# ============================================================

def build_syscall_mask_cwt(syscall_mask: bytes, private_key_bytes: bytes) -> bytes:
    claimset = {
        CLAIM_BITMASK: syscall_mask
    }
    return build_signed_cwt_from_claimset(claimset, private_key_bytes)


def build_sha256_cwt(blob: bytes, private_key_bytes: bytes, keyid: bytes = None) -> bytes:
    claimset = {
        CLAIM_SHA256: sha256(blob)
    }
    if keyid is not None:
        claimset[CLAIM_KEYID] = keyid
    return build_signed_cwt_from_claimset(claimset, private_key_bytes)


def build_container_object(container_uid: str, runtime_type: int, syscall_mask_cwt: bytes) -> dict:
    return {
        CONTAINER_UID: container_uid.encode("utf-8"),
        RUNTIME_TYPE: runtime_type,
        SYSCALL_MASK: syscall_mask_cwt
    }


def build_endpoint_object(endpoint_config: dict) -> dict:
    endpoint = {
        ENDPOINT_ID: endpoint_config["endpoint_id"],
        PEER_TYPE: parse_peer_type(endpoint_config["peer_type"]),
        PEER_ENDPOINT_ID: endpoint_config["peer_endpoint_id"],
        DIRECTION: parse_direction(endpoint_config["direction"]),
    }

    if "peer_uid" in endpoint_config and endpoint_config["peer_uid"] is not None:
        endpoint[PEER_UID] = endpoint_config["peer_uid"].encode("utf-8")

    if "authorization_code" in endpoint_config and endpoint_config["authorization_code"] is not None:
        endpoint[AUTHORIZATION_CODE] = hex_to_bytes(endpoint_config["authorization_code"])

    return endpoint


def build_security_object(
    start_exec_limit: int,
    loop_call_period: int,
    loop_exec_limit: int,
    loop_max_calls: int,
    stop_exec_limit: int,
    data_token: bytes,
    code_token: bytes,
    metadata_token: bytes,
) -> list:
    return [
        start_exec_limit,
        loop_call_period,
        loop_exec_limit,
        loop_max_calls,
        stop_exec_limit,
        data_token,
        code_token,
        metadata_token
    ]


def build_metadata_object(container_cbor: bytes, endpoints_cbor: bytes, security_cbor: bytes) -> dict:
    return {
        METADATA_CONTAINER: container_cbor,
        METADATA_ENDPOINTS: endpoints_cbor,
        METADATA_SECURITY: security_cbor
    }


# ============================================================
# Configuration validation
# ============================================================

def validate_config(config: dict):
    required_top_level = [
        "container_uid",
        "runtime_type",
        "syscall_mask",
        "endpoints",
        "private_key_file"
    ]

    for key in required_top_level:
        if key not in config:
            raise ValueError(f"Missing required field in JSON config: {key}")

    if not isinstance(config["container_uid"], str) or not config["container_uid"].strip():
        raise ValueError("The 'container_uid' field must be a non-empty string.")

    if not isinstance(config["endpoints"], list):
        raise ValueError("The 'endpoints' field must be a list.")

    for index, endpoint in enumerate(config["endpoints"]):
        for key in ["endpoint_id", "peer_type", "peer_endpoint_id", "direction"]:
            if key not in endpoint:
                raise ValueError(f"Missing required field in endpoints[{index}]: {key}")

        peer_type_value = parse_peer_type(endpoint["peer_type"])
        if peer_type_value == 0 and "peer_uid" not in endpoint:
            raise ValueError(
                f"endpoints[{index}]: 'peer_uid' is required when peer_type is 'container'"
            )

    if "security" in config:
        security = config["security"]
        required_security_fields = [
            "start_exec_limit",
            "loop_call_period",
            "loop_exec_limit",
            "loop_max_calls",
            "stop_exec_limit"
        ]
        for key in required_security_fields:
            if key not in security:
                raise ValueError(f"Missing required field in security: {key}")


def get_security_config(config: dict) -> dict:
    defaults = {
        "start_exec_limit": 100,
        "loop_call_period": 1000,
        "loop_exec_limit": 100,
        "loop_max_calls": 1000,
        "stop_exec_limit": 100
    }

    if "security" not in config:
        return defaults

    merged = defaults.copy()
    merged.update(config["security"])
    return merged


# ============================================================
# Metadata generation
# ============================================================

def generate_metadata_from_config(config: dict, base_dir: Path):
    validate_config(config)

    container_uid = config["container_uid"].strip()
    runtime_type = parse_runtime(config["runtime_type"])
    syscall_mask = hex_to_bytes(config["syscall_mask"])

    code_filename = f"{container_uid}.wasm"
    data_filename = f"{container_uid}.data"

    code_path = (base_dir / code_filename).resolve()
    data_path = (base_dir / data_filename).resolve()
    key_path = (base_dir / config["private_key_file"]).resolve()

    if not code_path.exists():
        raise FileNotFoundError(f"Code file not found: {code_path}")

    if not data_path.exists():
        raise FileNotFoundError(f"Data file not found: {data_path}")

    if not key_path.exists():
        raise FileNotFoundError(f"Private key file not found: {key_path}")

    code_blob = load_bytes(code_path)
    data_blob = load_bytes(data_path)
    private_key_text = load_text(key_path)
    private_key_bytes = hex_to_bytes(private_key_text)

    security_config = get_security_config(config)
    endpoints = [build_endpoint_object(endpoint) for endpoint in config["endpoints"]]

    syscall_mask_cwt = build_syscall_mask_cwt(syscall_mask, private_key_bytes)

    container_obj = build_container_object(container_uid, runtime_type, syscall_mask_cwt)
    container_cbor = cbor_encode(container_obj)

    endpoints_cbor = cbor_encode(endpoints)

    data_token = build_sha256_cwt(data_blob, private_key_bytes)
    code_token = build_sha256_cwt(code_blob, private_key_bytes)

    fake_metadata_token = bytes([0x00] * FAKE_METADATA_CWT_SIZE)

    security_obj_fake = build_security_object(
        security_config["start_exec_limit"],
        security_config["loop_call_period"],
        security_config["loop_exec_limit"],
        security_config["loop_max_calls"],
        security_config["stop_exec_limit"],
        data_token,
        code_token,
        fake_metadata_token
    )
    security_cbor_fake = cbor_encode(security_obj_fake)

    metadata_obj_fake = build_metadata_object(container_cbor, endpoints_cbor, security_cbor_fake)
    metadata_tagged_fake = tagged_cbor_encode(TINY_PART_TAG, metadata_obj_fake)

    metadata_hash_input = metadata_tagged_fake[:-FAKE_METADATA_CWT_SIZE]
    metadata_hash = sha256(metadata_hash_input)

    metadata_claimset = {
        CLAIM_SHA256: metadata_hash
    }
    metadata_token = build_signed_cwt_from_claimset(metadata_claimset, private_key_bytes)

    if len(metadata_token) != FAKE_METADATA_CWT_SIZE:
        raise ValueError(
            f"The generated metadata-token is {len(metadata_token)} bytes long, "
            f"but the specification requires exactly {FAKE_METADATA_CWT_SIZE} bytes."
        )

    security_obj = build_security_object(
        security_config["start_exec_limit"],
        security_config["loop_call_period"],
        security_config["loop_exec_limit"],
        security_config["loop_max_calls"],
        security_config["stop_exec_limit"],
        data_token,
        code_token,
        metadata_token
    )
    security_cbor = cbor_encode(security_obj)

    metadata_obj = build_metadata_object(container_cbor, endpoints_cbor, security_cbor)
    metadata_tagged = tagged_cbor_encode(TINY_PART_TAG, metadata_obj)

    return {
        "container_uid": container_uid,
        "metadata_tagged": metadata_tagged,
    }


# ============================================================
# Output writing
# ============================================================

def write_output(result: dict, base_dir: Path):
    container_uid = result["container_uid"]
    metadata_filename = f"{container_uid}.metadata"
    metadata_path = (base_dir / metadata_filename).resolve()

    metadata_path.write_bytes(result["metadata_tagged"])
    return metadata_path


# ============================================================
# Command-line interface
# ============================================================

def main():
    parser = argparse.ArgumentParser(description="TinyContainer metadata generator")
    parser.add_argument(
        "directory",
        help="Directory containing exactly one JSON config file, plus <container_uid>.wasm and <container_uid>.data"
    )
    args = parser.parse_args()

    base_dir = Path(args.directory).resolve()

    if not base_dir.exists():
        print(f"Error: directory not found: {base_dir}", file=sys.stderr)
        sys.exit(1)

    if not base_dir.is_dir():
        print(f"Error: path is not a directory: {base_dir}", file=sys.stderr)
        sys.exit(1)

    try:
        config_path = find_single_json_file(base_dir)
        config = json.loads(config_path.read_text(encoding="utf-8"))

        result = generate_metadata_from_config(config, base_dir)
        output_path = write_output(result, base_dir)

        print("Metadata generated successfully.")
        print(f"Config file: {config_path}")
        print(f"Output file: {output_path}")

    except Exception as exc:
        print(f"Error: {exc}", file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    main()

