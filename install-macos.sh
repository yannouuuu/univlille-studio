#!/bin/bash

ROOT_DIR=$HOME/Library
INSTALL_FONT_DIR=$ROOT_DIR/Fonts
# check with `kpsewhich -var-value TEXMFHOME`
INSTALL_TEX_DIR=$ROOT_DIR/texmf/tex/ULille

echo "copying tex files to $INSTALL_TEX_DIR"

mkdir -vp $INSTALL_TEX_DIR
cp -r tex doc img CONTRIBUTING.md LICENSE LISEZMOI README $INSTALL_TEX_DIR

sudo mktexlsr                                       

echo "copying font files to $INSTALL_FONT_DIR/ULille"

mkdir -vp "$INSTALL_FONT_DIR"/ULille
find fonts -name "*.?tf" -exec cp {} "$INSTALL_FONT_DIR/ULille" \; 

luaotfload-tool --update --force