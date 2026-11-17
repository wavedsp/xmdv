# Third-Party Notices

xmdv, the Linux port of WinMDV, is licensed under the MIT License; see
`LICENSE`. It includes or derives from the following third-party material.

## MD4C

xmdv statically links the MD4C Markdown parser (v0.6.0,
https://github.com/mity/md4c), fetched at build time at the same pinned commit
as WinMDV.

```text
# The MIT License (MIT)

Copyright © 2016-2026 Martin Mitáš

Permission is hereby granted, free of charge, to any person obtaining a
copy of this software and associated documentation files (the “Software”),
to deal in the Software without restriction, including without limitation
the rights to use, copy, modify, merge, publish, distribute, sublicense,
and/or sell copies of the Software, and to permit persons to whom the
Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included
in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED “AS IS”, WITHOUT WARRANTY OF ANY KIND, EXPRESS
OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
IN THE SOFTWARE.
```

## MarkText Ayu colour palettes

xmdv's Ayu Dark and Ayu Light colour schemes, the same as WinMDV's, use colour values adapted from
MarkText's Ayu Dark and Ayu Light themes (https://github.com/marktext/marktext). No MarkText source code
is included.

```text
MIT License

Copyright (c) 2017-present Luo Ran
Copyright (c) 2018-present MarkText Contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## GTK and gtkmm

xmdv links dynamically against GTK 4 (https://gtk.org), gtkmm 4
(https://gtkmm.org) and the libraries they depend on (GLib, glibmm, Pango,
pangomm, Cairo, cairomm, libsigc++). These are licensed under the GNU Lesser
General Public License, version 2.1 or later, and are not included in the
xmdv source or binaries: they are installed separately by the system package
manager, so they can be replaced with any compatible version.
