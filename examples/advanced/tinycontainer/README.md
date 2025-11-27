tinycontainer
=============

This application example demonstrates how to use TinyContainer.


Use Cases
=========

This example supports two primary use cases:

* **built-in container management**, in which containers are handles through the
  RIOT shell using a static list of containers that have been linked into the
  firmware.
* **OTA container management**, in which containers are controlled over the air
  using CoAP on the RIOT IPv6/BLE stack.


Usage
=====

To ease all operations, we provide a CLI tool named **`tinycontainerctl`**. It
can be used to:

* Configure TinyContainer
* Create containers, endpoints, and I/O drivers
* Manage container data
* Build and flash the system

To list all available commands, simply execute it without any arguments:

```
./tinycontainerctl
```

Below are the commands to run the default example on a dwm1001 board:

```
# Initialiaze the default build configuration
./tinycontainerctl setup init default

# Build, flash, and open a serial terminal
./tinycontainerctl generate all flash term
```

For another board just add a `BOARD=<board_name>` directive on the command
line.

> In addition to RIOT build dependencies, Tinycontainer requires having
>
> - the **version 4.4** or later of **GNU Make**.
> - the **version 9.0.0008** or later of **xxd** as provided by the **vim**
>   project.


The example adds several TinyContainer commands to the shell prompt:

* _list_, to display built-in containers
* _load_, to load a container
* _unload_, to unload a container
* _start_, to start a container
* _stop_, to stop a running container
* _status_, to query the running state

You can also use some usual RIOT commands like _ps_ to show a thread table.


Container definition
====================

In contrast to Docker, TinyContainer offers minimalist, lightweight containers
with a security-first design, specifically engineered for constrained devices.

A container *image* consists of three layers:

- **The code layer**, which provides the container logic and must implement
  three entry points: `on_start`, `on_loop`, and `on_stop`.
- **The data layer**, a key-value store encoded in CBOR.
- **The metadata layer**, which defines the container's runtime configuration
  (UID, resources, endpoints, access tokens, scheduling constraints).

While the code and data layers can be reused across containers, the metadata
layer uniquely defines each container instance.

Note that TinyContainer was not designed to allow the creation of multiple
container *instances* from a single container *image*. Indeed, only one
*container identifier* serves both to identify the container *image* and its
*instance*.


Container Data Management
-------------------------

The data layer of TinyContainer containers is a key-value database encoded in
CBOR. You can manage it using the command-line utility `tinycontainerctl`.

Before use, ensure you have installed the **mKVS** tool bundled with
TinyContainer (locate at RIOT path: `dist/tools/mKVS`). This tool is written in
python, and can be installed using `pip`:

```shell
# Install mKVS
$ cd <RIOT_ROOT>/dist/tools/mKVS
$ pip install .
```

Once installed, you can use `tinycontainerctl`. For instance to list
a container's data store, run:

```shell
# Exemple: list data for a container
$ ./tinycontainerctl container data simple_container list
```


Supported Boards
================

TinyContainer should be able to built on any board that has an Arm Cortex-M MCU.
This example is known to compile on following RIOT targets:

- `arduino-nano-33-ble`
- `arduino-nano-33-ble-sense`
- `dwm1001`
- `native32`
- `nrf52840dk`
- `nrf9160dk`

The number of container slots that a board can managed is limited by the amount
of RAM that can be assigned to them. This depends mainly on the amount of RAM
available on the board, the choosen slot size, or the RIOT features that are
activated.

To illustrate, here are some possible configurations, assuming the default slot
size of 2 KB (1 KB for the data layer and 1 KB for container binary):

- **1 container slot**, with network support and PSA cryptographic activated, on
  a **dwm1001** board with 64 KB of RAM.
- **4 container slots**, without network support and PSA cryptographic
  activated, on a **dwm1001** board with 64 KB of RAM.
- **8 container slots**, with network support and PSA cryptographic activated,
  on an **Arduino Nano 33** board with 256 KB of RAM.


Metadata and CWT
----------------

TinyContainer shall be provided with a well formatted metadata. Please refer to
the file under `sys/tinycontainer/metadata/doc`. An
[extensive explanation](containers/simple_container/simple_container.md) of how
to construct metadata is provided for the WAMR example `simple_example`.

Container Metadata depends on validation of some
[Cbor Web Token](https://www.rfc-editor.org/info/rfc8392). TinyContainer
currently only supports CWT of type `COSE_Sign1` signed using ED25519 algorithm
with a statically linked master key that is defined in the file
`sys/tinycontainer/security/ed25519.h`.


Cryptographic algorithm
-----------------------

TinyContainer implements the following algorithms:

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
API](https://doc.riot-os.org/group__sys__psa__crypto.html). To use this
cryptographic backend you have to set up it manually:

```
./tinycontainerctl setup set crypto psa
```


Networking
==========

By default, the network isn't activated. To build with networking capability,
configure it with the following command:

```
./tinycontainerctl setup set network on
```

Once activated, the device announces itself using the string
_TinyContainerNetwork_ as BLE node ID and can be remotely managed through CoAP
commands.

The supported CoAP commands are described in the file
```TinyContainerNetwork.md```.


License
=======

Copyright (C) 2023-2025 Orange

This file is subject to the terms and conditions of the GNU Lesser
General Public License v2.1. See the file LICENSE in the top level
directory for more details.

