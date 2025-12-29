#!/bin/bash

X11_INCLUDES="/nix/store/0gxrwp9xnzb5li8i7w3q7qmm0lm808qq-libX11-1.8.9-dev/include"
X11_INCLUDES="$X11_INCLUDES:/nix/store/6b2lg8af0iwklwl7hy90gg30nhhkr9fv-xorgproto-2023.2/include"
X11_INCLUDES="$X11_INCLUDES:/nix/store/0dc3l2207a676x11asvq56lz2sin9jc5-libXrandr-1.5.2-dev/include"
X11_INCLUDES="$X11_INCLUDES:/nix/store/0djzrg763km0v3w2cvbkp5kf4qjqap86-libXinerama-1.1.5-dev/include"
X11_INCLUDES="$X11_INCLUDES:/nix/store/05m5r0rhjj590x8npy5syc8sc0qzhf2s-libXcursor-1.2.0-dev/include"
X11_INCLUDES="$X11_INCLUDES:/nix/store/0sxcj3p8wr5a9rqx8ip2bdj0j8dz7ybx-libXext-1.3.4-dev/include"
X11_INCLUDES="$X11_INCLUDES:/nix/store/xs75zlmicy2r4wxnkhz3hnyqbjl1lqmj-libXrender-0.9.11-dev/include"
X11_INCLUDES="$X11_INCLUDES:/nix/store/y8d3qh3gmg4hcp5jj0ab5prp2qb2hg1z-libXi-1.8.1-dev/include"
X11_INCLUDES="$X11_INCLUDES:/nix/store/zg55qm1znvdhashy2ik4q1lh2zv0gkrz-libXfixes-6.0.0-dev/include"
X11_INCLUDES="$X11_INCLUDES:/nix/store/6xy33w41734n7zc4ds2azciw3z9mkrzs-libxcb-1.16-dev/include"

export CPLUS_INCLUDE_PATH="$X11_INCLUDES:$CPLUS_INCLUDE_PATH"
export C_INCLUDE_PATH="$CPLUS_INCLUDE_PATH"

if [ "$1" == "clean" ]; then
    rm -rf build
fi

mkdir -p build
cd build

if [ ! -f "Makefile" ]; then
    cmake .. -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_AR=/nix/store/2gkh9v7wrzjq6ws312c6z6ajwnjvwcmb-binutils-wrapper-2.44/bin/ar \
        -DCMAKE_RANLIB=/nix/store/2gkh9v7wrzjq6ws312c6z6ajwnjvwcmb-binutils-wrapper-2.44/bin/ranlib
fi

cmake --build . -j$(nproc)
