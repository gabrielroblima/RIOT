# Tinycontainer Metadata Generator

Generate metadata for Tinycontainer containers from JSON configuration file.
This script follows the simple\_container specification available in the project
examples.

## Requirements

- Python 3.13
- Dependencies listed in [requirements](requirements.txt).

## Usage

Provide the path to a container directory containing: 
- \<container\_uid\>.data
- \<container\_uid\>.wasm
- a JSON configuration file describing the container metadata

### Example configuration

```json
{
    "container_uid": "data_collection",
    "runtime_type": "wasm",
    "syscall_mask": "FF",
    "endpoints": [
    {
        "endpoint_id": 55,
        "peer_type": "local",
        "peer_endpoint_id": 55,
        "direction": "both"
    },
    {
        "endpoint_id": 66,
        "peer_type": "local",
        "peer_endpoint_id": 66,
        "direction": "both"
    }
    ],
    "security": {
        "start_exec_limit": 100,
        "loop_call_period": 1000,
        "loop_exec_limit": 100,
        "loop_max_calls": 1000,
        "stop_exec_limit": 100
    },
    "private_key_file": "private_key.txt"
}
```

"private\_key\_file" must point to the Ed25519 private key in used to sign the
metadata.

The generated metadata file is written to the container directory.

## Instalation

```bash
python3 -m venv .venv
source .venv/bin/activate
pip install -r requirements.txt
```

## Run

```bash
python3 tc_metadata_gen /path/to/container
```

License
-------------------------
Copyright (C) 2026 Orange

This file is subject to the terms and conditions of the GNU Lesser
General Public License v2.1. See the file LICENSE in the top level
directory for more details.

