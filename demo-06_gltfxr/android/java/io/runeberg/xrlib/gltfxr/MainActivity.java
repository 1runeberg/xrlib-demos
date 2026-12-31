// Copyright 2026-27 Rune Berg (http://runeberg.io | https://github.com/1runeberg)
// Licensed under Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
// SPDX-License-Identifier: Apache-2.0

package io.runeberg.xrlib.gltfxr;

public class MainActivity extends android.app.NativeActivity
{
    static
    {
        System.loadLibrary("gltfxr");
    }
}
