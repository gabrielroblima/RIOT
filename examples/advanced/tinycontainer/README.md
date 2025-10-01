tinycontainer
=============

This application example demonstrates how to use TinyContainer.

Use Cases
=========

This example supports two use cases:

* **built-in container management**, utilizing a shell UI and statically
  links containers.
* **OTA container management**, leveraging CoAP messages over the IPv6/BLE
  network stack supported by RIOT

Usage
=====

To ease all operations we provide a cli tool named `tinycontainerctl`. It can be
used to:

* Configure TinyContainer
* Create containers
* Create endpoints
* Create io drivers
* Manage container data
* Build and flash the system

To list all available commands, simply execute it without any arguments:

```
./tinycontainerctl
```

Below are the commands to run the default example on a dwm1001 board:

```
./tinycontainerctl setup init default
./tinycontainerctl generate all flash term
```

For another board just add a `BOARD=<board_name>` directive on the command
line.

The example adds several TinyContainer commands to the shell prompt:

* _list_, to display built-in containers
* _load_, to load a container
* _unload_, to unload a container
* _start_, to start running it
* _stop_, to halt the container
* _status_, to check if a container is running
* _wait_, to allow the container run for a while

You can also use the _ps_ command to display a table of threads.

Container definition
====================

In contrast to Docker, TinyContainer provides minimalist, lightweight containers
with a security-first design, specifically engineered for constrained devices.

First, TinyContainer was not designed to allow the creation of multiple
container *instances* from a single container *image*. Indeed, only one
*container identifier* serves both to identify the container *image* and its
*instance*.

A container *image* consists of three layers:

- **The code layer**, which provides the container logic and must implement
  three entry points: `on_start`, `on_loop`, and `on_stop`.
- **The data layer**, is a key-value store encoded in CBOR.
- **The metadata layer**, defines the container's runtime configuration
  (UID, resources, endpoints, access tokens, scheduling constraints).

Note that while the code and data layers can be reused across containers, the
metadata layer uniquely defines each container instance.

Container Data Management
-------------------------

The data layer of TinyContainer containers is a key-value database encoded in
CBOR. You can manage it using the command-line utility `tinycontainerctl`.

Before use, ensure you have installed the **mKVS** tool bundled with
TinyContainer (locate at RIOT path: `dist/tools/mKVS`). This tool is written in
python can be installed using `pip`:

```shell
$ cd <RIOT_ROOT>/dist/tools/mKVS
$ pip install .
```

Once installed, you can use `tinycontainerctl`. For instance to list
a container's data store, run:

```shell
$ ./tinycontainerctl container data simple_container list
```

Supported Boards
================

The tables below show the number of containers supported under different
configurations for each supported boards.

The first characters can be:

- '1', if we have successfully tested the configuration with at least one
  container.
- '.' if we have successfully built the configuration with at least one
  container.
- 'x' if the configuration could not run on at least one container.

The second characters use the symbol '2', '.' and 'x' in a similar way. And so
on for next characters.

with network and crypto deactivated
-----------------------------------

| Board                     | WebAssembly  | rBPF         | Jerryscript  |
|---------------------------|:------------:|:------------:|:------------:|
| native                    | `........`   | `........`   | `........`   |
| dwm1001                   | `1.....xx`   | `........`   | `........`   |
| nrf52840dk                | `........`   | `........`   | `........`   |
| arduino-nano-33-ble       | `1.......`   | `........`   | `........`   |
| arduino-nano-33-ble-sense | `........`   | `........`   | `........`   |
| nrf9160dk                 | `........`   | `........`   | `........`   |
| others                    | :x:          | :x:          | :x:          |

with network deactivated and crypto activated
---------------------------------------------

| Board                     | WebAssembly  | rBPF         | Jerryscript  |
|---------------------------|:------------:|:------------:|:------------:|
| native                    | `........`   | `........`   | `........`   |
| dwm1001                   | `1.....xx`   | `........`   | `........`   |
| nrf52840dk                | `........`   | `........`   | `........`   |
| arduino-nano-33-ble       | `xxxxxxxx`   | `xxxxxxxx`   | `xxxxxxxx`   |
| arduino-nano-33-ble-sense | `xxxxxxxx`   | `xxxxxxxx`   | `xxxxxxxx`   |
| nrf9160dk                 | `........`   | `........`   | `........`   |
| others                    | :x:          | :x:          | :x:          |

with network activated and crypto deactivated
------------------------------------------------

| Board                     | WebAssembly  | rBPF         | Jerryscript  |
|---------------------------|:------------:|:------------:|:------------:|
| native                    | `xxxxxxxx`   | `xxxxxxxx`   | `xxxxxxxx`   |
| dwm1001                   | `1.....xx`   | `........`   | `........`   |
| nrf52840dk                | `........`   | `........`   | `........`   |
| arduino-nano-33-ble       | `........`   | `........`   | `........`   |
| arduino-nano-33-ble-sense | `........`   | `........`   | `........`   |
| nrf9160dk                 | `xxxxxxxx`   | `xxxxxxxx`   | `xxxxxxxx`   |
| others                    | :x:          | :x:          | :x:          |

with network and crypto activated
---------------------------------

| Board                     | WebAssembly  | rBPF         | Jerryscript  |
|---------------------------|:------------:|:------------:|:------------:|
| native                    | `xxxxxxxx`   | `xxxxxxxx`   | `xxxxxxxx`   |
| dwm1001                   | `..xxxxxx`   | `....xxxx`   | `xxxxxxxx`   |
| nrf52840dk                | `........`   | `........`   | `........`   |
| arduino-nano-33-ble       | `xxxxxxxx`   | `xxxxxxxx`   | `xxxxxxxx`   |
| arduino-nano-33-ble-sense | `xxxxxxxx`   | `xxxxxxxx`   | `xxxxxxxx`   |
| nrf9160dk                 | `xxxxxxxx`   | `xxxxxxxx`   | `xxxxxxxx`   |
| others                    | :x:          | :x:          | :x:          |

Security
========

> [!WARNING]
> **The current implementation of TinyContainer crypto backend should not be
> used as is.**
>
> The crypto backend is still under development and may contain vulnerabilities
> or incomplete features. Additionally, the current code includes a hard-coded
> cryptographic key, which poses a significant security risk. Please refrain
> from using it in production environments until further notice.

Metadata and CWT
----------------

TinyContainer shall be provided with a well formatted Metadata. Please refer to
the file under `sys/tinycontainer/metadata/doc`. An
[extensive explation](containers/simple_container/simple_container.md) of how to
construct metadata is provided for the WAMR example `simple_example`.

Container Metadata depends on validation of some
[Cbor Web Token](https://www.rfc-editor.org/info/rfc8392). TinyContainer
currently only support CWT of type `COSE_Sign1` signed using ED25519 algorithm
with a statically linked master key that is defined in the file
`sys/tinycontainer/security/ed25519.h`.

Cryptographic Algorithm
-----------------------

TinyContainer supports/uses the following algorithms:

### Hash

- SHA256 (required)

### Mac

- HMAC_SHA256 (not used yet)

### Signature

- ED25519 (required)

### Encryption

- AES_128_CBC (not used yet)

Cryptographic backend
---------------------

TinyContainer should be configured with one of the supported cryptographic
backend. Currently, these backend are supported:

- None
- PSA

The *None* cryptographic backend just mocks cryptographic functions to
positively validate all operations, and so effectively deactivate it. This is
the default configuration. Note that metadata parsing is independent of the
crypto backend. Also, you are not allowed to provide any invalid metadata, such
as a non signed CWT.

The *PSA* cryptographic backend uses RIOT implementation of [PSA Cryptographic
API](https://doc.riot-os.org/group__sys__psa__crypto.html). To used this cryptographic backend you have to setup it manually:

```
./tinycontainerctl setup set crypto on
```

Networking
==========

By default, the network isn't activated. To build with networking capability,
configure it with following command:

```
./tinycontainerctl setup set network on
```

Once activated, the device announces itself using the string
_TinyContainerNetwork_ as BLE node ID and can be remotely managed through CoAP
commands.

The supported CoAP commands are describes in the file
```TinyContainerNetwork.md```.

License
=======

Copyright (C) 2023-2025 Orange

This file is subject to the terms and conditions of the GNU Lesser
General Public License v2.1. See the file LICENSE in the top level
directory for more details.
