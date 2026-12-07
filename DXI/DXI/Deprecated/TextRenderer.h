//Copyright, Damian Andrysiak 2025, All Rights Reserved.

#ifndef D3D12_TEXT_RENDERER_H_INCLUDED
#define D3D12_TEXT_RENDERER_H_INCLUDED

#include "pch.h"
#include "DXIHelpers.h"
#include "DXIMath.h"


struct TextVertex {
    TextVertex(float r, float g, float b, float a, float u, float v, float tw, float th, float x, float y, float w, float h) : Color(r, g, b, a), UV(u, v, tw, th), Pos(x, y, w, h) {}
    XMFLOAT4 Pos;
    XMFLOAT4 UV;
    XMFLOAT4 Color;
};

#endif // D3D12_TEXT_RENDERER_H_INCLUDED