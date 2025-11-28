---
title: "TinyContainer: Example of how to calculate a Container Metadata"
author: "Samuel Legouix (Orange)"
date: "November 2025"
abstract: "This document is part of TinyContainer. It details how to compute
           the CBOR encoding of the Metadata for the example container
           included in the source code of TinyContainer, named
           *simple_container*."
copyright: "Copyright (C) 2025 Orange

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
                                          /* resource to the device.          */

      "peer-endpoint-id: 10,              /* Identifier of the local          */
                                          /* resource to be used.             */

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
Data_Hash (sha256): 91AB6DA27A0C721A 328C4860F8C8DFAA
                    2E4A33E5A2B1BBE2 AE68FBA80F3F0D95
\end{verbatim}

Its claimset is just one private claim  for the SHA256 of the data:
\begin{verbatim}
Data_Claimset (diag):
  {
    -65537:h'91ab6ea27a0c721a328c4860f8c8efaa2d4a33d5a2b1bbd2ad68fba80f3f0e95'
  }
Data_Claimset:
  A13A00010000582091AB6EA27A0C721A328C4860F8C8EFAA2D4A33D5A2B1BBD2
  AD68FBA80F3F0E95
\end{verbatim}

For a signed CWT, we need to generate a COSE \texttt{Signature1} object:

\begin{verbatim}
Data_Sig_structure (diag):
  [
    "Signature1",
    h'',
    h'',
    h'A13A00010000582091AB6EA27A0C721A328C4860F8C8EFAA2D4A33D5A2B1BBD2
      AD68FBA80F3F0E95'
  ]
Data_Sig_structure:
  846A5369676E61747572653140405828A13A00010000582091AB6EA27A0C721A
  328C4860F8C8EFAA2D4A33D5A2B1BBD2AD68FBA80F3F0E95
\end{verbatim}

And, we sign it using EdDSA with a private key recognized by the targeted iot
device. Here, we are using the same private key as for Sycall Mask CWT:
\begin{verbatim}
  DF72e58D0F50918F 5EE566FC3204C5A8 CDDCD7B036F1003E AD419BB834622F8D
\end{verbatim}
And the signature of the COSE Signature structure is:

\begin{verbatim}
Data_Signature: 15ED30FC3C462057 DD04636336D33511
                31A9CA610EC9B7B2 66FE9B8A5AFB998B
                01E6C88645D9FA69 2ABA23A8011C10B6
                68B32B3B470692DC D27A45D6DDFDC60D
\end{verbatim}

Finally, we can construct the Data CWT:

\begin{verbatim}
Data_CWT (diag):
  [
    h'',
    {},
    h'A13A00010000582091AB6EA27A0C721A328C4860F8C8EFAA2D4A33D5A2B1BBD2
      AD68FBA80F3F0E95',
    h'15ED30FC3C462057DD04636336D3351131A9CA610EC9B7B266FE9B8A5AFB998B
      01E6C88645D9FA692ABA23A8011C10B668B32B3B470692DCD27A45D6DDFDC60D'
  ]
Data_CWT:
  8440A05828A13A00010000582091AB6EA27A0C721A328C4860F8C8EFAA2D4A33
  D5A2B1BBD2AD68FBA80F3F0E95584015ED30FC3C462057DD04636336D3351131
  A9CA610EC9B7B266FE9B8A5AFB998B01E6C88645D9FA692ABA23A8011C10B668
  B32B3B470692DCD27A45D6DDFDC60D
\end{verbatim}

### Encoding of Code Token

The Code token is a signed CWT which use the SHA256 of the code layer of the
container :

\begin{verbatim}
Code_Hash (sha256): h'1037DE0442C7A3C7 59CAA7BC7BDCC830
                      62A53E909A04C526 2406DA6E4ACA2975'
\end{verbatim}

Its claimset is just one private claim  for the SHA256 of the code:
\begin{verbatim}
Code_Claimset (diag):
  {
    -65537:h'1037de0442c7a3c759caa7bc7bdcc83062a53e909a04c5262406da6e4aca2975'}
  }
Code_Claimset:
  A13A0001000058201037DE0442C7A3C759CAA7BC7BDCC83062A53E909A04C526
  2406DA6E4ACA2975
\end{verbatim}

For a signed CWT, we need to generate a COSE \texttt{Signature1} object:

\begin{verbatim}
Code_Sig_structure (diag):
  [
    "Signature1",
    h'',
    h'',
    h'A13A0001000058201037DE0442C7A3C759CAA7BC7BDCC83062A53E909A04C526
      2406DA6E4ACA2975'
  ]
Code_Sig_structure:
  846A5369676E61747572653140405828A13A0001000058201037DE0442C7A3C7
  59CAA7BC7BDCC83062A53E909A04C5262406DA6E4ACA2975
\end{verbatim}

And, we sign it using EdDSA with a private key recognized by the targeted iot
device. Here, we are using the same private key as for Sycall Mask CWT:
\begin{verbatim}
  DF72e58D0F50918F 5EE566FC3204C5A8 CDDCD7B036F1003E AD419BB834622F8D
\end{verbatim}
And the signature of the COSE Signature structure is:

\begin{verbatim}
Code_Signature: 2A021443102121D8 FA238BBC430C09C2
                63BEF5E9CE5E5E44 2E80FB46BEBF5445
                903749FA1ED1042C 4A7B8F19579670F4
                9149E37158807ED0 CBAD28DA98594507
\end{verbatim}

Finally, we can construct the Code CWT:

\begin{verbatim}
Code_CWT (diag):
  [
    h'',
    {},
    h'A13A0001000058201037DE0442C7A3C759CAA7BC7BDCC83062A53E909A04C526
      2406DA6E4ACA2975',
    h'2A021443102121D8FA238BBC430C09C263BEF5E9CE5E5E442E80FB46BEBF5445
      903749FA1ED1042C4A7B8F19579670F49149E37158807ED0CBAD28DA98594507'
  ]
Code_CWT:
  8440A05828A13A0001000058201037DE0442C7A3C759CAA7BC7BDCC83062A53E
  909A04C5262406DA6E4ACA297558402A021443102121D8FA238BBC430C09C263
  BEF5E9CE5E5E442E80FB46BEBF5445903749FA1ED1042C4A7B8F19579670F491
  49E37158807ED0CBAD28DA98594507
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
    h'8440A05828A13A00010000582091AB6EA27A0C721A328C4860F8C8EFAA2D4A33
      D5A2B1BBD2AD68FBA80F3F0E95584015ED30FC3C462057DD04636336D3351131
      A9CA610EC9B7B266FE9B8A5AFB998B01E6C88645D9FA692ABA23A8011C10B668
      B32B3B470692DCD27A45D6DDFDC60D',
    h'8440A05828A13A0001000058201037DE0442C7A3C759CAA7BC7BDCC83062A53E
      909A04C5262406DA6E4ACA297558402A021443102121D8FA238BBC430C09C263
      BEF5E9CE5E5E442E80FB46BEBF5445903749FA1ED1042C4A7B8F19579670F491
      49E37158807ED0CBAD28DA98594507',
    h'0000000000000000000000000000000000000000000000000000000000000000
      0000000000000000000000000000000000000000000000000000000000000000
      0000000000000000000000000000000000000000000000000000000000000000
      000000000000000000000000000000'
  ]
Security_not_signed:
  8818641903E818641903E81864586F8440A05828A13A00010000582091AB6EA2
  7A0C721A328C4860F8C8EFAA2D4A33D5A2B1BBD2AD68FBA80F3F0E95584015ED
  30FC3C462057DD04636336D3351131A9CA610EC9B7B266FE9B8A5AFB998B01E6
  C88645D9FA692ABA23A8011C10B668B32B3B470692DCD27A45D6DDFDC60D586F
  8440A05828A13A0001000058201037DE0442C7A3C759CAA7BC7BDCC83062A53E
  909A04C5262406DA6E4ACA297558402A021443102121D8FA238BBC430C09C263
  BEF5E9CE5E5E442E80FB46BEBF5445903749FA1ED1042C4A7B8F19579670F491
  49E37158807ED0CBAD28DA98594507586F000000000000000000000000000000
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
      3: h'8818641903E818641903E81864586F8440A05828A13A00010000582091AB6EA2
           7A0C721A328C4860F8C8EFAA2D4A33D5A2B1BBD2AD68FBA80F3F0E95584015ED
           30FC3C462057DD04636336D3351131A9CA610EC9B7B266FE9B8A5AFB998B01E6
           C88645D9FA692ABA23A8011C10B668B32B3B470692DCD27A45D6DDFDC60D586F
           8440A05828A13A0001000058201037DE0442C7A3C759CAA7BC7BDCC83062A53E
           909A04C5262406DA6E4ACA297558402A021443102121D8FA238BBC430C09C263
           BEF5E9CE5E5E442E80FB46BEBF5445903749FA1ED1042C4A7B8F19579670F491
           49E37158807ED0CBAD28DA98594507586F000000000000000000000000000000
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
  01608818641903E818641903E81864586F8440A05828A13A00010000582091AB
  6EA27A0C721A328C4860F8C8EFAA2D4A33D5A2B1BBD2AD68FBA80F3F0E955840
  15ED30FC3C462057DD04636336D3351131A9CA610EC9B7B266FE9B8A5AFB998B
  01E6C88645D9FA692ABA23A8011C10B668B32B3B470692DCD27A45D6DDFDC60D
  586F8440A05828A13A0001000058201037DE0442C7A3C759CAA7BC7BDCC83062
  A53E909A04C5262406DA6E4ACA297558402A021443102121D8FA238BBC430C09
  C263BEF5E9CE5E5E442E80FB46BEBF5445903749FA1ED1042C4A7B8F19579670
  F49149E37158807ED0CBAD28DA98594507586F00000000000000000000000000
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
Metadata Hash (sha256): h'CB96106E84A443CEA D248896CB845B8E
                          F7E2C67A5F87D47B9 FE2A0B78AB052D5'
\end{verbatim}

Its claimset is just one private claim of the computed SHA256:
\begin{verbatim}
Metadata Claim (diag):
  {
    -65537: h'cb96106e84a443cead248896cb845b8ef7e2c67a5f87d47b9fe2a0b78ab052d5'
  }
Metadata Claimset:
  A13A000100005820CB96106E84A443CEAD248896CB845B8EF7E2C67A5F87D47B
  9FE2A0B78AB052D5
\end{verbatim}

For a signed CWT, we need to generate a COSE \texttt{Signature1} object:

\begin{verbatim}
Metadata_Sig_structure (diag):
  [
    "Signature1",
    h'',
    h'',
    h'A13A000100005820CB96106E84A443CEAD248896CB845B8EF7E2C67A5F87D47B
      9FE2A0B78AB052D5'
  ]
Metadata_Sig_structure:
  846A5369676E61747572653140405828A13A000100005820CB96106E84A443CE
  AD248896CB845B8EF7E2C67A5F87D47B9FE2A0B78AB052D5
\end{verbatim}

And, we sign it using EdDSA with a private key recognized by the targeted iot
device. Here, we are using the same private key as for Sycall Mask CWT:
\begin{verbatim}
  DF72e58D0F50918F 5EE566FC3204C5A8 CDDCD7B036F1003E AD419BB834622F8D
\end{verbatim}
And the signature of the COSE Signature structure is:

\begin{verbatim}
Metadata_Claimset_Signature: 3C2FB3702F0AAA45 0ED98872331AFEEE
                             39387DD6D6AE31E8 F46C2A1785FAD7D4
                             72DF01C5B5EEC849 706FE687AF2B07D5
                             8FB181C18EE75607 7BB41AE480578400
\end{verbatim}

Finally, we can construct the Metadata CWT:

\begin{verbatim}
Metadata_CWT (diag):
  [
    h'',
    {},
    h'A13A000100005820CB96106E84A443CEAD248896CB845B8EF7E2C67A5F87D47B
      9FE2A0B78AB052D5',
    h'3C2FB3702F0AAA450ED98872331AFEEE39387DD6D6AE31E8F46C2A1785FAD7D4
      72DF01C5B5EEC849706FE687AF2B07D58FB181C18EE756077BB41AE480578400'
  ]
Metadata_CWT:
  8440A05828A13A000100005820CB96106E84A443CEAD248896CB845B8EF7E2C6
  7A5F87D47B9FE2A0B78AB052D558403C2FB3702F0AAA450ED98872331AFEEE39
  387DD6D6AE31E8F46C2A1785FAD7D472DF01C5B5EEC849706FE687AF2B07D58F
  B181C18EE756077BB41AE480578400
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
      3: h'8818641903E818641903E81864586F8440A05828A13A00010000582091AB6EA2
           7A0C721A328C4860F8C8EFAA2D4A33D5A2B1BBD2AD68FBA80F3F0E95584015ED
           30FC3C462057DD04636336D3351131A9CA610EC9B7B266FE9B8A5AFB998B01E6
           C88645D9FA692ABA23A8011C10B668B32B3B470692DCD27A45D6DDFDC60D586F
           8440A05828A13A0001000058201037DE0442C7A3C759CAA7BC7BDCC83062A53E
           909A04C5262406DA6E4ACA297558402A021443102121D8FA238BBC430C09C263
           BEF5E9CE5E5E442E80FB46BEBF5445903749FA1ED1042C4A7B8F19579670F491
           49E37158807ED0CBAD28DA98594507586F8440A05828A13A000100005820CB96
           106E84A443CEAD248896CB845B8EF7E2C67A5F87D47B9FE2A0B78AB052D55840
           3C2FB3702F0AAA450ED98872331AFEEE39387DD6D6AE31E8F46C2A1785FAD7D4
           72DF01C5B5EEC849706FE687AF2B07D58FB181C18EE756077BB41AE480578400'
    }
  )
Metadata_not_signed:
  DB54696E7950415254A3015864A3015073696D706C655F636F6E7461696E6572
  020403584C8440A046A139FFFF41FF5840B6AFFE10971CB69A64BA9C1756D9FC
  2E6A9BC43AF153C56AEB6D169CDFC099DFDCDA94B89F5B02D730C8430016CF47
  B40497DF688E4E8FF33B566BE4C4E69C0D024B81A401187B0201040A05020359
  01608818641903E818641903E81864586F8440A05828A13A00010000582091AB
  6EA27A0C721A328C4860F8C8EFAA2D4A33D5A2B1BBD2AD68FBA80F3F0E955840
  15ED30FC3C462057DD04636336D3351131A9CA610EC9B7B266FE9B8A5AFB998B
  01E6C88645D9FA692ABA23A8011C10B668B32B3B470692DCD27A45D6DDFDC60D
  586F8440A05828A13A0001000058201037DE0442C7A3C759CAA7BC7BDCC83062
  A53E909A04C5262406DA6E4ACA297558402A021443102121D8FA238BBC430C09
  C263BEF5E9CE5E5E442E80FB46BEBF5445903749FA1ED1042C4A7B8F19579670
  F49149E37158807ED0CBAD28DA98594507586F8440A05828A13A000100005820
  CB96106E84A443CEAD248896CB845B8EF7E2C67A5F87D47B9FE2A0B78AB052D5
  58403C2FB3702F0AAA450ED98872331AFEEE39387DD6D6AE31E8F46C2A1785FA
  D7D472DF01C5B5EEC849706FE687AF2B07D58FB181C18EE756077BB41AE48057
  8400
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

## Online resources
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
