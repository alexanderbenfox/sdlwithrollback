#!/bin/bash
set -e
cd "$(dirname "$0")"          # run from resources/shaders/ no matter where it's invoked

SHADERC=../../build/external/bgfx/bin/shaderc
SRC=src
OUT=metal
INC=include

echo "Compiling vs_sprite..."
$SHADERC -f $SRC/vs_sprite.sc -o $OUT/vs_sprite.bin --type vertex --platform osx -p metal -i $INC --varyingdef $SRC/varying_sprite.def.sc
echo "Compiling fs_sprite..."
$SHADERC -f $SRC/fs_sprite.sc -o $OUT/fs_sprite.bin --type fragment --platform osx -p metal -i $INC --varyingdef $SRC/varying_sprite.def.sc
echo "Compiling fs_color..."
$SHADERC -f $SRC/fs_color.sc -o $OUT/fs_color.bin --type fragment --platform osx -p metal -i $INC --varyingdef $SRC/varying_sprite.def.sc
echo "Compiling vs_color3d..."
$SHADERC -f $SRC/vs_color3d.sc -o $OUT/vs_color3d.bin --type vertex --platform osx -p metal -i $INC --varyingdef $SRC/varying_color3d.def.sc
echo "Compiling fs_color3d..."
$SHADERC -f $SRC/fs_color3d.sc -o $OUT/fs_color3d.bin --type fragment --platform osx -p metal -i $INC --varyingdef $SRC/varying_color3d.def.sc
echo "Compiling vs_shadow_depth..."
$SHADERC -f $SRC/vs_shadow_depth.sc -o $OUT/vs_shadow_depth.bin --type vertex --platform osx -p metal -i $INC --varyingdef $SRC/varying_shadow_depth.def.sc
echo "Compiling fs_shadow_depth..."
$SHADERC -f $SRC/fs_shadow_depth.sc -o $OUT/fs_shadow_depth.bin --type fragment --platform osx -p metal -i $INC --varyingdef $SRC/varying_shadow_depth.def.sc
echo "Compiling vs_shadow_sprite..."
$SHADERC -f $SRC/vs_shadow_sprite.sc -o $OUT/vs_shadow_sprite.bin --type vertex --platform osx -p metal -i $INC --varyingdef $SRC/varying_shadow_sprite.def.sc
echo "Compiling fs_shadow_sprite..."
$SHADERC -f $SRC/fs_shadow_sprite.sc -o $OUT/fs_shadow_sprite.bin --type fragment --platform osx -p metal -i $INC --varyingdef $SRC/varying_shadow_sprite.def.sc
