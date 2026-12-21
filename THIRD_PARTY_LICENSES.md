# Third-party licenses

| Dependency | Version (pinned) | Used for | License |
|---|---|---|---|
| [JUCE](https://github.com/juce-framework/JUCE) | 8.0.15 | Framework, plugin wrappers | Dual: JUCE commercial license (Starter/Indie/Pro) **or** AGPLv3. Some modules (juce_core, juce_audio_basics, juce_audio_devices, juce_events…) are ISC. |
| VST3 SDK (bundled with JUCE) | as shipped by JUCE 8.0.15 | VST3 format | MIT (since VST3 SDK 3.8) |
| [clap-juce-extensions](https://github.com/free-audio/clap-juce-extensions) | `main` @ 3837f4a | CLAP format | MIT |
| [CLAP](https://github.com/free-audio/clap) | 1.2.10 | CLAP API headers | MIT |
| [clap-helpers](https://github.com/free-audio/clap-helpers) | as pinned by clap-juce-extensions | CLAP helpers | MIT |
| [signalsmith-stretch](https://github.com/Signalsmith-Audio/signalsmith-stretch) | 1.4.0 | HQ pitch engine | MIT |
| [signalsmith-linear](https://github.com/Signalsmith-Audio/linear) | 0.6.4 | FFT/STFT used by signalsmith-stretch; real FFTs of the pitch detector | MIT |
| [PFFFT](https://bitbucket.org/jpommier/pffft) | `master` @ 67a4a6a | Real FFTs of the pitch detector (Windows, Linux builds) | FFTPACK (BSD-like): the notice below must ship with binaries |
| [Catch2](https://github.com/catchorg/Catch2) | v3.16.1 | Unit tests only (not shipped) | BSL-1.0 |

## CI-only tools (not shipped)
| Tool | Version | License |
|---|---|---|
| [pluginval](https://github.com/Tracktion/pluginval) | v1.0.4 | GPLv3 (tool only, not linked) |
| [clap-validator](https://github.com/free-audio/clap-validator) | 0.3.2 | MIT |

## Planned (not used yet)
| Dependency | When | License |
|---|---|---|
| Celemony ARA SDK 2.3.0 | after phase 10 (postponed) | Apache 2.0 |
| AAX SDK | optional, needs an Avid developer account | Avid license agreement |

## Build / packaging tools (not shipped)
| Tool | Used for | License |
|---|---|---|
| [Inno Setup 6](https://jrsoftware.org/isinfo.php) | Windows installer | Inno Setup license (free, permissive) |
| [Python-Markdown](https://github.com/Python-Markdown/markdown) | User guide HTML | BSD-3-Clause |

## License notices that must accompany binaries

### PFFFT

```
Copyright (c) 2013  Julien Pommier ( pommier@modartt.com )

Based on original fortran 77 code from FFTPACKv4 from NETLIB,
authored by Dr Paul Swarztrauber of NCAR, in 1985.

As confirmed by the NCAR fftpack software curators, the following
FFTPACKv5 license applies to FFTPACKv4 sources. My changes are
released under the same terms.

FFTPACK license:

http://www.cisl.ucar.edu/css/software/fftpack5/ftpk.html

Copyright (c) 2004 the University Corporation for Atmospheric
Research ("UCAR"). All rights reserved. Developed by NCAR's
Computational and Information Systems Laboratory, UCAR,
www.cisl.ucar.edu.

Redistribution and use of the Software in source and binary forms,
with or without modification, is permitted provided that the
following conditions are met:

- Neither the names of NCAR's Computational and Information Systems
Laboratory, the University Corporation for Atmospheric Research,
nor the names of its sponsors or contributors may be used to
endorse or promote products derived from this Software without
specific prior written permission.

- Redistributions of source code must retain the above copyright
notices, this list of conditions, and the disclaimer below.

- Redistributions in binary form must reproduce the above copyright
notice, this list of conditions, and the disclaimer below in the
documentation and/or other materials provided with the
distribution.

THIS SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
NONINFRINGEMENT. IN NO EVENT SHALL THE CONTRIBUTORS OR COPYRIGHT
HOLDERS BE LIABLE FOR ANY CLAIM, INDIRECT, INCIDENTAL, SPECIAL,
EXEMPLARY, OR CONSEQUENTIAL DAMAGES OR OTHER LIABILITY, WHETHER IN AN
ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS WITH THE
SOFTWARE.
```
