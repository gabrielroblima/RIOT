---
title: "TinyContainer: Example of how to calculate a Container Metadata"
author: "Samuel Legouix (Orange)"
date: "June 2025"
abstract: "This document is part of TinyContainer. It details how to compute
           the CBOR encoding of the Metadata for the example container
           included in the source code of TinyContainer, named
           *simple_container*."
copyright: "Copyright (c) 2025 Orange

            This file is subject to the terms and conditions of the GNU Lesser
            General Public License v2.1. See the file LICENSE in the top level
            directory for more details."
header-includes:
  - \usepackage{fancyhdr}
  - \pagestyle{fancy}
  - \fancyhead[L]{}
  - \fancyhead[C]{\texttt{Copyright (c) 2025 Orange} \\[2ex] 
    TinyContainer\texttt{:} Example of how to calculate a Container Metadata}
  - \fancyhead[R]{}
---

# Metadata of the Simple Container Example

In the next section we will produce a CBOR encoding for the following metadata.
For convenience it is represented here in JSON format:

\begin{verbatim}
[
  "container": {

    "container-uid": "simple_container",  /* Identifier of the container.     */

    "runtime-type": "runtime-wasm",       /* This is a WASM container.        */

    "syscall-mask": "11111111"            /* All native functions can be      */
                                          /* called by the container. This    */
                                          /* value is a CBOR Web Token.       */
  },
  "endpoints": [
    {
      "endpoint-id": 123,                 /* Identifier used by the container */
                                          /* to open the endpoint.            */

      "peer-type": peer-type-local",      /* The endpoint goes to a local     */
                                          /* ressource to the device.         */

      "peer-endpoint-id: 10,              /* Identifier of the local          */
                                          /* ressource to be used.            */

      "direction": "both"                 /* Input and output operations are  */
                                          /* allowed to this endpoint.        */
    }
  ],
  "security": [
      "start-exec-limit": 100,            /* These values are used to finely  */
      "loop-call-period": 1000,           /* control how the container is     */
      "loop-exec-limit": 100,             /* called and how long it is        */
      "loop-max-calls": 1000,             /* allowed to execute.              */
      "stop-exec-limit": 100,             /*                                  */

      "data-token": "...",                /* These values are three CBOR Web  */
      "code-token": "...",                /* Token for the data layer, the    */
      "metadata-token": "..."             /* code layer and the metadata of   */
                                          /* the container.                   */
  ]
]
\end{verbatim}

The full specification of Metadata, in CDDL format, is listed in appendix B of
this document.

# Generation of the CBOR of the Metadata

## Metadata Container Object

### Encoding of the UID

The container identifier is "\texttt{simple\_container}". In hexa, this value is
encoded as \texttt{h'73696D706C655F636F6E7461696E6572'}.

### Encoding of the Runtime Type

The container code shall be run using the Web Assembly runtime which is encoded
as number $4$.

### Encoding of the Syscall Mask

The cantainer is allowed to call all native function. Also, we need to set the 
value \texttt{h'FF'} as syscall mask.

The syscall mask is encoded as a CBOR Web Token (CWT) with a claimset with just
one claim:

\begin{verbatim}
SyscallMask_Claimset (diag): {-65536: h'FF'}
SyscallMask_Claimset: A139FFFF41FF
\end{verbatim}

For a signed CWT, we need to generate a COSE \texttt{Signature1} object:

\begin{verbatim}
SyscallMask_Sig_structure (diag): ["Signature1",h'',h'',h'A139FFFF41FF']
SyscallMask_Sig_structure: 846A5369676E617475726531404046A139FFFF41FF
\end{verbatim}

And, we sign it using EdDSA with a private key recognized by the targeted iot
device. Here, we are using:
\begin{verbatim}
  DF72e58D0F50918F 5EE566FC3204C5A8 CDDCD7B036F1003E AD419BB834622F8D
\end{verbatim}
as private key. And the signature of the COSE Signature structure is:

\begin{verbatim}
SyscallMask_Signature: B6AFFE10971CB69A 64BA9C1756D9FC2E
                       6A9BC43AF153C56A EB6D169CDFC099DF
                       DCDA94B89F5B02D7 30C8430016CF47B4
                       0497DF688E4E8FF3 3B566BE4C4E69C0D
\end{verbatim}

Finally, we can construct the Syscall Mask CWT:

\begin{verbatim}
SyscallMask_CWT (diag):
  [
    h'',
    {},
    h'A139FFFF41FF',
    h'B6AFFE10971CB69A64BA9C1756D9FC2E6A9BC43AF153C56AEB6D169CDFC099DF
      DCDA94B89F5B02D730C8430016CF47B40497DF688E4E8FF33B566BE4C4E69C0D'
  ]
SyscallMask_CWT:
  8440A046A139FFFF41FF5840B6AFFE10971CB69A64BA9C1756D9FC2E6A9BC43A
  F153C56AEB6D169CDFC099DFDCDA94B89F5B02D730C8430016CF47B40497DF68
  8E4E8FF33B566BE4C4E69C0D
\end{verbatim}

### Container object

Putting it all together, we can construct our container object:

\begin{verbatim}
Container (diag):
  {
    1: h'73696D706C655F636F6E7461696E6572',
    2: 4,
    3: h'8440A046A139FFFF41FF5840B6AFFE10971CB69A64BA9C1756D9FC2E6A9BC43A
         F153C56AEB6D169CDFC099DFDCDA94B89F5B02D730C8430016CF47B40497DF68
         8E4E8FF33B566BE4C4E69C0D'
  }
Container:
  A3015073696D706C655F636F6E7461696E6572020403584C8440A046A139FFFF
  41FF5840B6AFFE10971CB69A64BA9C1756D9FC2E6A9BC43AF153C56AEB6D169C
  DFC099DFDCDA94B89F5B02D730C8430016CF47B40497DF688E4E8FF33B566BE4
  C4E69C0D
\end{verbatim}

## Metadata Endpoints Object

The endpoints object of the metadata is an array of endpoint. Here we just
define one endpoint which will be visible for the endpoint using the endpoint
identifier $123$.

This endpoint identifier is mapped to the *local* endpoint (the type value is
$1$) with *identifier* $10$, and read/write operations are permitted (the
direction is set to *both*, encoded as number $2$).

\begin{verbatim}
Endpoint (diag): [{1: 123, 2: 1, 4: 10, 5: 2}]
Endpoint: 81A401187B0201040A0502
\end{verbatim}

## Metadata Security Object

The Security Object of Metadata contains timing controls and signatures of the
data, the code, and the metadata of the container.

### Timing values

The timing control values for the container is defined as:

- the container shall start in less than 0.1 second (encoded in millisecond as
  $100$
- the container $\texttt{loop()}$ function will be called at a frequency of 1
  second (encoded in millisecond as $1000$)
- each call to container $\texttt{loop()}$ function shall execute in less than
  0.1 seconds (encoded in millisecond as $100$)
- the container will be call up to $1000$ times
- the container shall stop in less than 0.1 second (encoded in millisecond as
  $100$)

### Encoding of Data Token

The data token is a signed CWT which use the SHA256 of the data layer of the
container :

\begin{verbatim}
Data_Hash (sha256): 1C18B9681E7f34E9 79DC4C9973F1e9D7
                    23AA5166A39A45E9 A5E2DA6D968C2281
\end{verbatim}

Its claimset is just one private claim  for the SHA256 of the data:
\begin{verbatim}
Data_Claimset (diag):
  {
    -65537:h'1c18b9681e7f34e979dc4c9973f1e9d723aa5166a39a45e9a5e2da6d968c2281'
  }
Data_Claimset:
  A13A0001000058201C18B9681E7F34E979DC4C9973F1E9D723AA5166A39A45E9
  A5E2DA6D968C2281
\end{verbatim}

For a signed CWT, we need to generate a COSE \texttt{Signature1} object:

\begin{verbatim}
Data_Sig_structure (diag):
  [
    "Signature1",
    h'',
    h'',
    h'A13A0001000058201C18B9681E7F34E979DC4C9973F1E9D723AA5166A39A45E9
      A5E2DA6D968C2281']
Data_Sig_structure:
  846A5369676E61747572653140405828A13A0001000058201C18B9681E7F34E9
  79DC4C9973F1E9D723AA5166A39A45E9A5E2DA6D968C2281
\end{verbatim}

And, we sign it using EdDSA with a private key recognized by the targeted iot
device. Here, we are using the same private key as for Sycall Mask CWT:
\begin{verbatim}
  DF72e58D0F50918F 5EE566FC3204C5A8 CDDCD7B036F1003E AD419BB834622F8D
\end{verbatim}
And the signature of the COSE Signature structure is:

\begin{verbatim}
Data_Signature: BECDAC531D2515E5 D7400919B9718BBA
                B0D98DCA44AFFCD9 195DAA6EFA2BEECD
                28130FF8F029C2DE FACF3E86F60CC39C
                62FD67C367F51947 043E128DEA6D6801
\end{verbatim}

Finally, we can construct the Data CWT:

\begin{verbatim}
Data_CWT (diag):
  [
    h'',
    {},
    h'A13A0001000058201C18B9681E7F34E979DC4C9973F1E9D723AA5166A39A45E9
      A5E2DA6D968C2281',
    h'BECDAC531D2515E5D7400919B9718BBAB0D98DCA44AFFCD9195DAA6EFA2BEECD
      28130FF8F029C2DEFACF3E86F60CC39C62FD67C367F51947043E128DEA6D6801'
  ]
Data_CWT:
  8440A05828A13A0001000058201C18B9681E7F34E979DC4C9973F1E9D723AA51
  66A39A45E9A5E2DA6D968C22815840BECDAC531D2515E5D7400919B9718BBAB0
  D98DCA44AFFCD9195DAA6EFA2BEECD28130FF8F029C2DEFACF3E86F60CC39C62
  FD67C367F51947043E128DEA6D6801
\end{verbatim}

### Encoding of Code Token

The Code token is a signed CWT which use the SHA256 of the code layer of the
container :

\begin{verbatim}
Code_Hash (sha256): h'F11773C48072CCFF D6A26197CC4D29E7
                      86DCA2783931DA81 DF007B4B8D1A138B'
\end{verbatim}

Its claimset is just one private claim  for the SHA256 of the code:
\begin{verbatim}
Code_Claimset (diag):
  {
    -65537:h'f11773c48072ccffd6a26197cc4d29e786dca2783931da81df007b4b8d1a138b'}
  }
Code_Claimset:
  A13A000100005820F11773C48072CCFFD6A26197CC4D29E786DCA2783931DA81
  DF007B4B8D1A138B
\end{verbatim}

For a signed CWT, we need to generate a COSE \texttt{Signature1} object:

\begin{verbatim}
Code_Sig_structure (diag):
  [
    "Signature1",
    h'',
    h'',
    h'A13A000100005820F11773C48072CCFFD6A26197CC4D29E786DCA2783931DA81
      DF007B4B8D1A138B']
Code_Sig_structure:
  846A5369676E61747572653140405828A13A000100005820F11773C48072CCFF
  D6A26197CC4D29E786DCA2783931DA81DF007B4B8D1A138B
\end{verbatim}

And, we sign it using EdDSA with a private key recognized by the targeted iot
device. Here, we are using the same private key as for Sycall Mask CWT:
\begin{verbatim}
  DF72e58D0F50918F 5EE566FC3204C5A8 CDDCD7B036F1003E AD419BB834622F8D
\end{verbatim}
And the signature of the COSE Signature structure is:

\begin{verbatim}
Code_Signature: 7670FABB442BA4FC D80C8366FBD7AA68
                FE7747B66B66CD69 B3F89EE96568094F
                ACD74D725700ED64 E7B7C3CF4E81BE92
                4663017DF4D21D30 DAFA41DAD62CBB0D
\end{verbatim}

Finally, we can construct the Code CWT:

\begin{verbatim}
Code_CWT (diag):
  [
    h'',
    {},
    h'A13A000100005820F11773C48072CCFFD6A26197CC4D29E786DCA2783931DA81
      DF007B4B8D1A138B',
    h'7670FABB442BA4FCD80C8366FBD7AA68FE7747B66B66CD69B3F89EE96568094F
      ACD74D725700ED64E7B7C3CF4E81BE924663017DF4D21D30DAFA41DAD62CBB0D'
  ]
Code_CWT:
  8440A05828A13A000100005820F11773C48072CCFFD6A26197CC4D29E786DCA2
  783931DA81DF007B4B8D1A138B58407670FABB442BA4FCD80C8366FBD7AA68FE
  7747B66B66CD69B3F89EE96568094FACD74D725700ED64E7B7C3CF4E81BE9246
  63017DF4D21D30DAFA41DAD62CBB0D
\end{verbatim}

### Encoding of a fake Metadata Token

Construction of the Metadata Token requires having the Metadata Object! Also, as
a first step, we will use a fake CWT for the Metadata Token. We known that a CWT
with a SHA256 claim and signed using EdDSA takes exactly 111 bytes. Also we just
create a fake CWT with all 111 bytes having a zero value:

\begin{verbatim}
Meta_fake_CWT:
  0000000000000000000000000000000000000000000000000000000000000000
  0000000000000000000000000000000000000000000000000000000000000000
  0000000000000000000000000000000000000000000000000000000000000000
  000000000000000000000000000000
\end{verbatim}

### Encoding of the Security object

We can now construct a Security object without a fake Security Token :

\begin{verbatim}
Security_not_signed (diag):
  [
    100,
    1000,
    100,
    1000,
    100,
    h'8440A05828A13A0001000058201C18B9681E7F34E979DC4C9973F1E9D723AA51
      66A39A45E9A5E2DA6D968C22815840BECDAC531D2515E5D7400919B9718BBAB0
      D98DCA44AFFCD9195DAA6EFA2BEECD28130FF8F029C2DEFACF3E86F60CC39C62
      FD67C367F51947043E128DEA6D6801',h'8440A05828A13A000100005820F117
      73C48072CCFFD6A26197CC4D29E786DCA2783931DA81DF007B4B8D1A138B5840
      7670FABB442BA4FCD80C8366FBD7AA68FE7747B66B66CD69B3F89EE96568094F
      ACD74D725700ED64E7B7C3CF4E81BE924663017DF4D21D30DAFA41DAD62CBB0D',
    h'0000000000000000000000000000000000000000000000000000000000000000
      0000000000000000000000000000000000000000000000000000000000000000
      0000000000000000000000000000000000000000000000000000000000000000
      000000000000000000000000000000'
  ]
Security_not_signed:
  8818641903E818641903E81864586F8440A05828A13A0001000058201C18B968
  1E7F34E979DC4C9973F1E9D723AA5166A39A45E9A5E2DA6D968C22815840BECD
  AC531D2515E5D7400919B9718BBAB0D98DCA44AFFCD9195DAA6EFA2BEECD2813
  0FF8F029C2DEFACF3E86F60CC39C62FD67C367F51947043E128DEA6D6801586F
  8440A05828A13A000100005820F11773C48072CCFFD6A26197CC4D29E786DCA2
  783931DA81DF007B4B8D1A138B58407670FABB442BA4FCD80C8366FBD7AA68FE
  7747B66B66CD69B3F89EE96568094FACD74D725700ED64E7B7C3CF4E81BE9246
  63017DF4D21D30DAFA41DAD62CBB0D586F000000000000000000000000000000
  0000000000000000000000000000000000000000000000000000000000000000
  0000000000000000000000000000000000000000000000000000000000000000
  0000000000000000000000000000000000000000000000000000000000000000
\end{verbatim}

## Metadata Object

Putting it all together, we can now construct a Metadata Object with a fake
Metadata Token:

\begin{verbatim}
Metadata_not_signed (diag):
  6082514239057121876(
    {
      1: h'A3015073696D706C655F636F6E7461696E6572020403584C8440A046A139FFFF
           41FF5840B6AFFE10971CB69A64BA9C1756D9FC2E6A9BC43AF153C56AEB6D169C
           DFC099DFDCDA94B89F5B02D730C8430016CF47B40497DF688E4E8FF33B566BE4
           C4E69C0D',
      2: h'81A401187B0201040A0502',
      3: h'8818641903E818641903E81864586F8440A05828A13A0001000058201C18B968
           1E7F34E979DC4C9973F1E9D723AA5166A39A45E9A5E2DA6D968C22815840BECD
           AC531D2515E5D7400919B9718BBAB0D98DCA44AFFCD9195DAA6EFA2BEECD2813
           0FF8F029C2DEFACF3E86F60CC39C62FD67C367F51947043E128DEA6D6801586F
           8440A05828A13A000100005820F11773C48072CCFFD6A26197CC4D29E786DCA2
           783931DA81DF007B4B8D1A138B58407670FABB442BA4FCD80C8366FBD7AA68FE
           7747B66B66CD69B3F89EE96568094FACD74D725700ED64E7B7C3CF4E81BE9246
           63017DF4D21D30DAFA41DAD62CBB0D586F000000000000000000000000000000
           0000000000000000000000000000000000000000000000000000000000000000
           0000000000000000000000000000000000000000000000000000000000000000
           0000000000000000000000000000000000000000000000000000000000000000'
    }
  )
Metadata_not_signed:
  DB54696E7950415254A3015864A3015073696D706C655F636F6E7461696E6572
  020403584C8440A046A139FFFF41FF5840B6AFFE10971CB69A64BA9C1756D9FC
  2E6A9BC43AF153C56AEB6D169CDFC099DFDCDA94B89F5B02D730C8430016CF47
  B40497DF688E4E8FF33B566BE4C4E69C0D024B81A401187B0201040A05020359
  01608818641903E818641903E81864586F8440A05828A13A0001000058201C18
  B9681E7F34E979DC4C9973F1E9D723AA5166A39A45E9A5E2DA6D968C22815840
  BECDAC531D2515E5D7400919B9718BBAB0D98DCA44AFFCD9195DAA6EFA2BEECD
  28130FF8F029C2DEFACF3E86F60CC39C62FD67C367F51947043E128DEA6D6801
  586F8440A05828A13A000100005820F11773C48072CCFFD6A26197CC4D29E786
  DCA2783931DA81DF007B4B8D1A138B58407670FABB442BA4FCD80C8366FBD7AA
  68FE7747B66B66CD69B3F89EE96568094FACD74D725700ED64E7B7C3CF4E81BE
  924663017DF4D21D30DAFA41DAD62CBB0D586F00000000000000000000000000
  0000000000000000000000000000000000000000000000000000000000000000
  0000000000000000000000000000000000000000000000000000000000000000
  0000000000000000000000000000000000000000000000000000000000000000
  0000
\end{verbatim}

We can now signed the Metadata Object excluding the last 111 bytes.

### Encoding of the Metadata Token

The Metadata token is a signed CWT which use the SHA256 of the Metadata object
excluding the last 111 bytes:

\begin{verbatim}
Metadata Hash (sha256): h'CE1C6098447B97FF CfC6C8C9E4274703
                          C76B1738E395470C 1F35A7CDEE0009D7'
\end{verbatim}

Its claimset is just one private claim of the computed SHA256:
\begin{verbatim}
Metadata Claim (diag):
  {
    -65537: h'ce1c6098447b97ffcfc6c8c9e4274703c76b1738e395470c1f35a7cdee0009d7'
  }
Metadata Claimset:
  A13A000100005820CE1C6098447B97FFCFC6C8C9E4274703C76B1738E395470C
  1F35A7CDEE0009D7
\end{verbatim}

For a signed CWT, we need to generate a COSE \texttt{Signature1} object:

\begin{verbatim}
Metadata_Sig_structure (diag):
  [
    "Signature1",
    h'',
    h'',
    h'A13A000100005820CE1C6098447B97FFCFC6C8C9E4274703C76B1738E395470C
      1F35A7CDEE0009D7'
  ]
Metadata_Sig_structure:
  846A5369676E61747572653140405828A13A000100005820CE1C6098447B97FF
  CFC6C8C9E4274703C76B1738E395470C1F35A7CDEE0009D7
\end{verbatim}

And, we sign it using EdDSA with a private key recognized by the targeted iot
device. Here, we are using the same private key as for Sycall Mask CWT:
\begin{verbatim}
  DF72e58D0F50918F 5EE566FC3204C5A8 CDDCD7B036F1003E AD419BB834622F8D
\end{verbatim}
And the signature of the COSE Signature structure is:

\begin{verbatim}
Metadata_Claimset_Signature: 2C2472668DDEB38B 276451FEA09438D4
                             7FBDF7F150F0F210 0C386488CAD95A12
                             4AA0319CE240CA87 A5842318A0E70296
                             188FA551A0CFDBED 63911556F443040E
\end{verbatim}

Finally, we can construct the Metadata CWT:

\begin{verbatim}
Metadata_CWT (diag):
  [
    h'',
    {},
    h'A13A000100005820CE1C6098447B97FFCFC6C8C9E4274703C76B1738E395470C
      1F35A7CDEE0009D7',
    h'2C2472668DDEB38B276451FEA09438D47FBDF7F150F0F2100C386488CAD95A12
      4AA0319CE240CA87A5842318A0E70296188FA551A0CFDBED63911556F443040E'
  ]
Metadata_CWT:
  8440A05828A13A000100005820CE1C6098447B97FFCFC6C8C9E4274703C76B17
  38E395470C1F35A7CDEE0009D758402C2472668DDEB38B276451FEA09438D47F
  BDF7F150F0F2100C386488CAD95A124AA0319CE240CA87A5842318A0E7029618
  8FA551A0CFDBED63911556F443040E
\end{verbatim}


### Encoding of the Metadata Object

And to conclude, we can now construct the Metadata object:

\begin{verbatim}
Metadata_signed (diag):
  6082514239057121876(
    {
      1: h'A3015073696D706C655F636F6E7461696E6572020403584C8440A046A139FFF
           F41FF5840B6AFFE10971CB69A64BA9C1756D9FC2E6A9BC43AF153C56AEB6D16
           9CDFC099DFDCDA94B89F5B02D730C8430016CF47B40497DF688E4E8FF33B566
           BE4C4E69C0D',
      2: h'81A401187B0201040A0502',
      3: h'8818641903E818641903E81864586F8440A05828A13A0001000058201C18B968
           1E7F34E979DC4C9973F1E9D723AA5166A39A45E9A5E2DA6D968C22815840BECD
           AC531D2515E5D7400919B9718BBAB0D98DCA44AFFCD9195DAA6EFA2BEECD2813
           0FF8F029C2DEFACF3E86F60CC39C62FD67C367F51947043E128DEA6D6801586F
           8440A05828A13A000100005820F11773C48072CCFFD6A26197CC4D29E786DCA2
           783931DA81DF007B4B8D1A138B58407670FABB442BA4FCD80C8366FBD7AA68FE
           7747B66B66CD69B3F89EE96568094FACD74D725700ED64E7B7C3CF4E81BE9246
           63017DF4D21D30DAFA41DAD62CBB0D586F8440A05828A13A000100005820CE1C
           6098447B97FFCFC6C8C9E4274703C76B1738E395470C1F35A7CDEE0009D75840
           2C2472668DDEB38B276451FEA09438D47FBDF7F150F0F2100C386488CAD95A12
           4AA0319CE240CA87A5842318A0E70296188FA551A0CFDBED63911556F443040E'
    }
  )
Metadata_signed:
  DB54696E7950415254A3015864A3015073696D706C655F636F6E7461696E6572
  020403584C8440A046A139FFFF41FF5840B6AFFE10971CB69A64BA9C1756D9FC
  2E6A9BC43AF153C56AEB6D169CDFC099DFDCDA94B89F5B02D730C8430016CF47
  B40497DF688E4E8FF33B566BE4C4E69C0D024B81A401187B0201040A05020359
  01608818641903E818641903E81864586F8440A05828A13A0001000058201C18
  B9681E7F34E979DC4C9973F1E9D723AA5166A39A45E9A5E2DA6D968C22815840
  BECDAC531D2515E5D7400919B9718BBAB0D98DCA44AFFCD9195DAA6EFA2BEECD
  28130FF8F029C2DEFACF3E86F60CC39C62FD67C367F51947043E128DEA6D6801
  586F8440A05828A13A000100005820F11773C48072CCFFD6A26197CC4D29E786
  DCA2783931DA81DF007B4B8D1A138B58407670FABB442BA4FCD80C8366FBD7AA
  68FE7747B66B66CD69B3F89EE96568094FACD74D725700ED64E7B7C3CF4E81BE
  924663017DF4D21D30DAFA41DAD62CBB0D586F8440A05828A13A000100005820
  CE1C6098447B97FFCFC6C8C9E4274703C76B1738E395470C1F35A7CDEE0009D7
  58402C2472668DDEB38B276451FEA09438D47FBDF7F150F0F2100C386488CAD9
  5A124AA0319CE240CA87A5842318A0E70296188FA551A0CFDBED63911556F443
  040E
\end{verbatim}

# Annexe A - References

## RFC
- \texttt{https://www.rfc-editor.org/rfc/rfc8949}, Concise Binary Object
  Representation (CBOR)
- \texttt{https://www.rfc-editor.org/frc/rfc8610}, Concise Data
  Definition Language (CDDL): A Notational Convention to Express Concise Binary
  Object Representation (CBOR) and JSON Data Structures
- \texttt{https://www.rfc-editor.org/rfc/rfc9052}, CBOR Object Signing and
  Encryption (COSE): Structures and Process
- \texttt{https://www.rfc-editor.org/rfc/rfc8392}, CBOR Web Token (CWT)

## Online ressources
- \texttt{https://cbor.me/}, playground CBOR
- \texttt{https://cyphr.me/ed25519\_tool/ed.html}, ED25519 signature calculator

# Annexe B - Metadata CDDL Specification

\begin{verbatim}
$ cat RIOT/sys/tinycontainer/metadata/doc/tinycontainer_metadata.cddl
;
;  Copyright (C) 2024 Orange
;
; This file is subject to the terms and conditions of the GNU Lesser
; General Public License v2.1. See the file LICENSE in the top level
; directory for more details.
;
; @author      Samuel legouix <samuel.legouix@orange.com>

; CDDL specification for TinyContainer Metadata

; ========
; metadata
; ========

metadata-tag = #6.6082514239057121876(metadata) ; decimal(hex("tinyPART")) gives
                                                ; 6082514239057121876
metadata = {
    metadata-container => bstr .cbor container
    metadata-endpoints => bstr .cbor endpoints
    metadata-security => bstr .cbor security
}

metadata-container = 1
metadata-endpoints = 2
metadata-security  = 3

; =========
; container
; =========

container = {
    container-uid => bstr
    runtime-type => runtime-types
    syscall-mask => bstr .cbor cwt
}

container-uid = 1
runtime-type = 2
syscall-mask = 3

runtime-types /= runtime-undefined
runtime-types /= runtime-native
runtime-types /= runtime-shell
runtime-types /= runtime-bpf
runtime-types /= runtime-wasm
runtime-types /= runtime-javacard-applet
runtime-types /= runtime-javascript
runtime-types /= runtime-python

; we don't know how to run the container code (e.g. before container building step)
runtime-undefined = 0

; the container code shall be run as native code on the IoT device
runtime-native = 1

; the container code is a list of commands in UTF-8 that can be run using IoT device shell
runtime-shell = 2

; the container code shall be run as binary inside a virtual machine
runtime-bpf = 3               ; virtual machine is BPF
runtime-wasm = 4              ; virtual machine is WebAssembly
runtime-javacard-applet = 5   ; virtual machine is Java Card

; the container code is a script to be run using an interpreter
runtime-javascript = 6        ; interpreter is ECMAScript
runtime-python = 7            ; interpreter is Python

; =========
; endpoints
; =========

endpoints = [ * endpoint ]
endpoint = {
    endpoint-id => uint
    peer-type => &peer-types
    ?peer-uid => bstr ; the peer-uid shall be set only for a container peer
    peer-endpoint-id => uint
    direction => &directions
    ? authorization-code => bstr .cbor cwt
}

endpoint-id = 1
peer-type = 2
peer-types = ( peer-type-container: 0, peer-type-local: 1, peer-type-remote: 2 )
peer-uid = 3
peer-endpoint-id = 4
direction = 5
directions = ( in: 0, out: 1, both: 2)
authorization-code = 6

; ========
; security
; ========

security = [
    start-exec-limit: uint           ; in ms
    loop-call-period: uint           ; in ms
    loop-exec-limit: uint            ; in ms
    loop-max-calls: uint             ; in number of loop call
    stop-exec-limit: uint            ; in ms
    data-token: bstr .cbor cwt       ; claimset contains the data sha256
    code-token: bstr .cbor cwt       ; claimset contains the code sha256
    metadata-token: bstr .cbor cwt   ; claimset contains the metadata sha256
                                     ; It shall be computed without the last 111
                                     ; bytes required to store the CWT
]

checksum = COSE_Mac / COSE_Sign
COSE_Mac = COSE_Mac_Tagged / COSE_Mac0_Tagged
COSE_Sign = COSE_Mac_Tagged / COSE_Mac0_Tagged

; ==================
; from RFC8392 - CWT
; ==================

cwt = cwt_tagged / COSE_messages
cwt_tagged = #6.61( COSE_Tagged_Message )

; =======================================================
; TinyContainer private Claim Names, Keys and Value Types
; =======================================================

; TinyContainer defines two private claims:
;
; +---------+--------+-------------+
; | Name    | key    | Value Type  |
; +---------+--------+-------------+
; | bitmask | -65536 | byte string |
; | sha256  | -65537 | byte string |
; | keyid   | -65538 | byte string |
; +---------+--------+-------------+

CWT_claimset /= CWT_BitMask
             /= CWT_Code
             /= CWT_Data
             /= CWT_Meta
             /= nil       ; for implicilty provided claimset (for future used)

CWT_BitMask = {
    bitmask: bstr         ; the least significant bit is located at position
                          ; 0 of the rightmost byte.
}
CWT_Code = {
    sha256: bstr .size 32 ; the sha256 sum of the raw bytes of the container
                          ; code
    ?keyid: bstr          ; not yet implemented
}
CWT_Data = {
    sha256: bstr .size 32 ; the sha256 sum of the raw bytes of the container
                          ; data
    ?keyid: bstr          ; not yet implemented
}
CWT_Meta = {
    sha256: bstr .size 32 ; the sha256 sum of the raw bytes of the container
                          ; metadata with the all bytes of the metadata token
                          ; ignored.
                          ; One way is to populate the metadata with a fake
                          ; metadata token, then to compute the metadata token
                          ; based on metadata bytes minus the last 111 bytes
                          ; (the size of the metadata token), and finally
                          ; replace the 111 last bytes with the metadata token.
                          ; A 111-bytes string conveniently filled with 0x00
                          ; bytes can be used as fake metadata token.
}

bitmask = -65536
sha256 = -65537
keyid = -65538

; ===================
; from RFC8152 - COSE
; ===================

COSE_Messages = COSE_Untagged_Message / COSE_Tagged_Message

COSE_Tagged_Message = COSE_Sign_Tagged / COSE_Sign1_Tagged /
    COSE_Encrypt_Tagged / COSE_Encrypt0_Tagged /
    COSE_Mac_Tagged / COSE_Mac0_Tagged
COSE_Untagged_Message = COSE_Sign / COSE_Sign1 /
   COSE_Encrypt / COSE_Encrypt0 /
   COSE_Mac / COSE_Mac0

COSE_Mac0_Tagged = #6.17(COSE_Mac0)
COSE_Sign1_Tagged = #6.18(COSE_Sign1)
;Not yet supported:
;COSE_Mac_Tagged = #6.97(COSE_Mac)
;COSE_Sign_Tagged = #6.98(COSE_Sign)
;COSE_Encrypt_Tagged = #6.96(COSE_Encrypt)
;COSE_Encrypt0_Tagged = #6.16(COSE_Encrypt0)

COSE_MAC0 = [
    Headers,
    payload: bstr / nil,
    tag: bstr,
]
COSE_Sign1 = [
    Headers,
    payload: bstr / nil,
    signature : bstr
]

; headers isn't supported yet. Also we are using empty values.
Headers = (
    protected : bstr .size 0,
    unprotected : {}
)

; signature shall be computed against Sig_structure.
; if there are no protected attributes, a bstr of length zero is used.
Sig_structure = [
    context : "Signature" / "Signature1" / "CounterSignature",
    body_protected : empty_or_serialized_map,
    ? sign_protected : empty_or_serialized_map,
    external_aad : bstr,
    payload : bst
]
\end{verbatim}

