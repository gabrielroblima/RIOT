#!/usr/bin/env python3

#  Copyright (C) 2025 Orange
#
# This file is subject to the terms and conditions of the GNU Lesser
# General Public License v2.1. See the file LICENSE in the top level
# directory for more details.
#
# @author      Samuel legouix <samuel.legouix@orange.com>

"""
mKVS - mini Key Value Store

Description
-----------

Mini KVS is a database designed to handle a basic key-value store file. It
allows to manage items stored in a database file encoding using a key-value map
encoded in CBOR format.

File format
-----------

The File must start by 6D6B4B5653 (CBOR #tag(1833653843). Next, it must contains
a CBOR map whose items are key-value pairs. An item key is of type unsigned
integer, corresponding to major CBOR type 0 while an item value is of type byte
strings, corresponding to major CBOR type 2.

Here, is a formal definition of the format used to encode the database using
CDDL notation:

```cddl
mKVS = #6.1833653843({
    items
})

items = (
    * item
)

item = key => value

key: uint,
value: bstr
```

Supported Operations
--------------------

The following operations are defined:

- Creation of an empty map stored in a new file
- list key-value pairs of the map stored in a file
- add a new key-value pair to the map stored in a file
- update the value associated with key of the map stored in a file
- delete a key-value pair from the map stored in a file

Usage
----

    usage: mKVS <command> <file> [<key> [<value>]]

    <command>: 'create' | 'list' | 'add' | 'update' | 'delete' (mandatory
    <file>: a file name (mandatory)
    <key>: an unsigned integer (required for add/update/delete)
    <value>: a hexadecimal bytes string (required for add/update)
"""

import argparse
import binascii
import cbor2
import os
import sys
import textwrap

CBOR_MKVS_TAG = 1833653843  # 6D4B5653 => mKVS


class MKVSErrors:
    FileNotFound = type('FileNotFoundError', (Exception,), {})
    FileAlreadyExist = type('FileNotFoundError', (Exception,), {})
    CouldNotSave = type('CouldNotSaveError', (Exception,), {})
    CouldNotLoad = type('CouldNotLoadError', (Exception,), {})
    InvalidFormat = type('InvalidFormatError', (Exception,), {})
    KeyNotFound = type('KeyNotFoundError', (Exception,), {})
    DuplicateKey = type('DuplicateKeyError', (Exception,), {})


def check_args(args):
    """checks command-line arguments."""
    COMMANDS = {
        'add': {
            'want_key': True,
            'want_value': True
        },
        'create': {
            'want_key': False,
            'want_value': False
        },
        'delete': {
            'want_key': True,
            'want_value': False
         },
        'list': {
            'want_key': False,
            'want_value': False
        },
        'update': {
            'want_key': True,
            'want_value': True
        },
    }

    cmd_args = COMMANDS[args.command]

    if cmd_args['want_key'] is True and args.key is None:
        raise argparse.ArgumentTypeError("key argument is required")

    if cmd_args['want_value'] is True and args.value is None:
        raise argparse.ArgumentTypeError("value argument is required")


def handle_create(file_path):
    """Create an empty database stored encoded in mKVS in a new file."""
    if os.path.exists(file_path):
        raise MKVSErrors.FileAlreadyExist(
            f"Error: The file '{file_path}' already exist."
        )

    try:
        store_mkvs(file_path, {})
    except Exception as e:
        raise MKVSErrors.CouldNotSave(
            f"Error: Could not create new file '{file_path}' ({e})"
        )


def handle_delete(file_path, key_str):
    """Delete an entry with the specified key from a mKVS file."""
    cbor_map = load_mkvs(file_path)
    if cbor_map is None:
        return

    if key_str in cbor_map:
        del cbor_map[key_str]
        store_mkvs(file_path, cbor_map)


def handle_list(file_path):
    """List all items of a file encoded in mKVS."""
    cbor_map = load_mkvs(file_path)

    if cbor_map is None:
        return

    for k, v in sorted(cbor_map.items()):
        if isinstance(k, int) and isinstance(v, bytes):
            hex_value = binascii.hexlify(v).decode().upper()
            print(f"{k:>15}: h'{hex_value}'")


def is_cmd(s):
    cmds = {'create', 'add', 'delete', 'list', 'update'}
    if s not in cmds:
        raise argparse.ArgumentTypeError(f"Command should be one of {cmds}")
    return s


def is_hex_string(s):
    try:
        return binascii.unhexlify(s)
    except ValueError as e:
        raise argparse.ArgumentTypeError(f"Invalid hexadecimal string: {e}")


def is_uint(s):
    try:
        number = int(s)
    except ValueError as e:
        raise argparse.ArgumentTypeError(f"Invalid unsigned integer: {e}")
    if number < 0:
        raise argparse.ArgumentTypeError("Invalid unsigned integer")
    return number


def load_mkvs(file_path):
    """decode a file in mKVS format and return a map."""
    if not os.path.exists(file_path):
        raise MKVSErrors.FileAlreadyExist(
            f"The file '{file_path}' does not exist."
        )

    try:
        with open(file_path, 'rb') as f:
            content = cbor2.load(f)
            if not (
                isinstance(content, cbor2.CBORTag)
                and content.tag == CBOR_MKVS_TAG
                and isinstance(content.value, dict)
            ):
                raise MKVSErrors.InvalidFormat(
                    f"File '{file_path}' seems not in mKVS format.")
            return content.value
    except Exception as e:
        raise MKVSErrors.CouldNotLoad(f"Could not read file: {e}")


def handle_set_key(file_path, key, hex_value, updating):
    "Add/update an entry in a mKVS file."""
    cbor_map = load_mkvs(file_path)

    if cbor_map is None:
        return

    if updating is True and key not in cbor_map:
        raise MKVSErrors.KeyNotFound(
            f"Error: key '{key}' not found in '{file_path}'"
        )

    if updating is False and key in cbor_map:
        raise MKVSErrors.DuplicateKey(
            f"Error: key '{key}' already exist in '{file_path}'"
        )

    cbor_map[key] = hex_value

    store_mkvs(file_path, cbor_map)


def store_mkvs(file_path, data):
    """Encode a map into mKVS format to a file."""
    try:
        with open(file_path, 'wb') as f:
            cbor2.dump(cbor2.CBORTag(CBOR_MKVS_TAG, data), f)
    except Exception as e:
        raise MKVSErrors.CouldNotSave(f"Error: Could not write file: {e}")
        sys.exit(1)


def main(args):

    try:
        check_args(args)
    except Exception as e:
        print(f"Error: {e}")
        sys.exit(1)

    handlers = {
        'add': lambda: handle_set_key(args.file, args.key, args.value, False),
        'create': lambda: handle_create(args.file),
        'delete': lambda: handle_delete(args.file, args.key),
        'list': lambda: handle_list(args.file),
        'update': lambda: handle_set_key(args.file, args.key, args.value, True)
    }

    if args.command in handlers:
        try:
            handlers[args.command]()
        except Exception as e:
            print(f"Error: {e}")
            sys.exit(1)
    else:
        print(f"Error: Invalid or supported command '{args.command}'")
        sys.exit(1)


def init():
    parser = argparse.ArgumentParser(description=textwrap.dedent("""\
        mKVS - mini Key Value Store
    """))
    parser.add_argument('command', help=textwrap.dedent("""\
        One of 'create', 'list', 'add', 'update', or 'delete'
    """), type=is_cmd)
    parser.add_argument('file', help=textwrap.dedent("""\
        A file encoded in mKVS format
    """))
    parser.add_argument('key', help=textwrap.dedent("""\
        The item key, must be an unsigned integer
    """), nargs='?', type=is_uint)
    parser.add_argument('value', help=textwrap.dedent("""\
        The item value, must be a hexadecimal bytes string
    """), nargs='?', type=is_hex_string)

    return main(parser.parse_args())


if __name__ == "__main__":
    raise SystemExit(init())
