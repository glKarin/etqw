#include "../idlib/precompiled.h"
#pragma hdrstop

#include "../tr_local.h"

#include "vk_gl.h"

extern int GL_GetDrawMode(GLenum mode);

void VKGL_FUNC(glVertexAttribPointer) (GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void *pointer)
{
	if (index == PC_ATTRIB_INDEX_VERTEX) // only binding if vertex position(xyz is starting in idDrawVert)
	{
		//printf("xxx %p %p\n", pointer,vertexCache.BufferBinding_VK());
		R_VK_CmdBindVertexBuffer(vertexCache.BufferBinding_VK(), (uintptr_t)pointer);
		//printf("yyy %p %p\n", pointer,vertexCache.BufferBinding_VK());
	}
}

void VKGL_FUNC(glDrawElements) (GLenum mode, GLsizei count, GLenum type, const void *indices)
{
	const int size = type == GL_UNSIGNED_SHORT ? sizeof(unsigned short) : sizeof(unsigned int);
	const bool indexCacheBinding = VK_NULL_HANDLE != vertexCache.IndexBufferBinding_VK(); // indices are in GPU memory

	if (indexCacheBinding)
		R_VK_CmdBindIndexBuffer(vertexCache.IndexBufferBinding_VK(), (uintptr_t)indices);
	else // indices are in CPU memory, transfer to GPU temp memory
	{
		vertCache_t *indexCache = vertexCache.AllocFrameTempInRendering_VK((void *)indices, count * size, true);
		void *mustFirstCallThisAndCannotInline = vertexCache.Position(indexCache);
		//printf("qqq %p %p\n", indices,vertexCache.IndexBufferBinding_VK());
		R_VK_CmdBindIndexBuffer(vertexCache.IndexBufferBinding_VK(), (uintptr_t)mustFirstCallThisAndCannotInline);
		//printf("www %p %p\n", indices,vertexCache.IndexBufferBinding_VK());
	}

	globalState_t lastSt1 = vk_backend.state.st1;
	R_VK_Begin(GL_GetDrawMode(mode));
    R_VK_CmdDrawIndexed(count, 0/*offset / size*/, 0);
	vk_backend.state.st1 = lastSt1;

	if (!indexCacheBinding) // reset if indices are in CPU memory
		vertexCache.UnbindIndex();
}

void VKGL_FUNC(glBindBuffer) (GLenum target, GLuint buffer)
{
	VKBuffer_t *buf = vk_context.buffers.list[buffer];
	if(target == GL_ELEMENT_ARRAY_BUFFER)
		vertexCache.BindIndexBuffer_VK(buffer && buf ? buf->buffer : NULL);
	else
		vertexCache.BindBuffer_VK(buffer && buf ? buf->buffer : NULL);
}

static int GL_GetTextureType(GLenum target)
{
	switch(target)
	{
		case GL_TEXTURE_2D:
			return TUT_2D;
		case GL_TEXTURE_CUBE_MAP:
			return TUT_CUBEMAP;
		case GL_TEXTURE_2D_ARRAY:
			return TUT_2D_ARRAY;
			break;
		default:
			return -1;
	}
}

void VKGL_FUNC(glBindTexture)( GLenum target, GLuint texture )
{
	int tut = GL_GetTextureType(target);
	if (tut == -1)
		return;

	if (*((int *)&texture) != VKHANDLE_INVALID)
		R_VK_BindType(tut, vk_context.images.list[texture]);
	else
		R_VK_BindType(tut, NULL);
}

void R_VK_BindTexture( GLenum target, VKImage_t *image )
{
	int tut = GL_GetTextureType(target);
	if (tut == -1)
		return;

	R_VK_BindType(tut, image);
}

// pointer must in CPU
void * R_VK_VertexAttribPointer (GLint size, const void *pointer)
{
	vertCache_t *vertCache = vertexCache.AllocFrameTempInRendering_VK((void *)pointer, size, false);
	return (idDrawVert *)vertexCache.Position_VK(vertCache);
}

float srgb_to_linear_f(float x)
{
	if (x < 0.04045f)
		return x / 12.92f;
	return powf((x + 0.055f) / 1.055f, 2.4f);
}

// 输入：srgb编码的字节 0~255
// 输出：线性 0~255 的uint8
uint8_t srgb_byte_to_linear_rgba8(uint8_t src)
{
	float f = src / 255.0f;
	float lin = srgb_to_linear_f(f);
	if (lin < 0.f) lin = 0.f;
	if (lin > 1.f) lin = 1.f;
	return (uint8_t)(lin * 255.0f + 0.5f);
}

void VKGL_FUNC(glReadPixels) (GLint x, GLint y, GLsizei width, GLsizei height, GLenum format, GLenum type, void *pixels)
{
	int size = width * height * 4;
	VKBufferMap_t map;
	VKZERO(map);

	R_VK_BeginStageReadBuffer();

	R_VK_AllocStageReadBuffer(size, &map);

	VK_CopyColorAttachmentImageToBuffer(map.buffer, NULL, x, vk_context.swapchain.height - y - height, width, height, map.offset, width, height, vk_buffer.stagingReadBuffer.currentStageCommandBuffer);

	R_VK_EndStageReadBuffer();

	//VK_WaitIdle();

	//VK_ReadBuffer(map.buffer, pixels, map.offset, map.size, map.ptr);
	memcpy(pixels, map.ptr, size);

#if 0

	byte *dst = (byte *)pixels;
	for (int i = 0; i < width * height; i++)
	{
		int off = i * 4;
		dst[off + 0] = srgb_byte_to_linear_rgba8(dst[off + 0]);
		dst[off + 1] = srgb_byte_to_linear_rgba8(dst[off + 1]);
		dst[off + 2] = srgb_byte_to_linear_rgba8(dst[off + 2]);
		dst[off + 3] = dst[off + 3]; // alpha不变
	}

	R_WritePNG("test_capture.png", (const byte *)dst, width, height, 4, false);
#endif
}

/**
1    0    0    0
0   -1    0    0
0    0  0.5  0.5
0    0    0    1
 */
void R_VK_ClipSpaceZAndFlipY( float dst[ 16 ], const float src[ 16 ] )
{
	if ( dst != src )
	{
		memcpy( dst, src, 16 * sizeof( float ) );
	}
	for ( int col = 0; col < 4; col++ )
	{
		// Z: [-1,1] -> [0,1]
		dst[ col * 4 + 2 ] = 0.5f * ( src[ col * 4 + 2 ] + src[ col * 4 + 3 ] );
		// Y 轴翻转：NDC Y = -Y
		dst[ col * 4 + 1 ] = -src[ col * 4 + 1 ];
	}
}

/**
1    0    0    0
0   -1    0    0
0    0  0.5  0.5
0    0    0    1
 */
void R_VK_ClipSpaceZAndFlipY_RowMajor( float dst[ 16 ], const float src[ 16 ] )
{
	if (dst != src) memcpy(dst, src, 16 * sizeof(float));

	// 行主序：m[row*4+col]
	for (int col = 0; col < 4; col++)
	{
		// 第2行 = 0.5 * 第2行 + 0.5 * 第3行（Z修正）
		dst[2 * 4 + col] = 0.5f * (src[2 * 4 + col] + src[3 * 4 + col]);
		// 翻转第1行（Y）
		dst[1 * 4 + col] = -src[1 * 4 + col];
	}
}

void R_VK_ClipSpaceZ( float dst[ 16 ], const float src[ 16 ] )
{
	if ( dst != src )
	{
		memcpy( dst, src, 16 * sizeof( float ) );
	}
	for ( int col = 0; col < 4; col++ )
	{
		// Z: [-1,1] -> [0,1]
		dst[ col * 4 + 2 ] = 0.5f * ( src[ col * 4 + 2 ] + src[ col * 4 + 3 ] );
	}
}

void R_VK_FlipY( float dst[ 16 ], const float src[ 16 ] )
{
	if ( dst != src )
	{
		memcpy( dst, src, 16 * sizeof( float ) );
	}
	for ( int col = 0; col < 4; col++ )
	{
		// Y 轴翻转：NDC Y = -Y
		dst[ col * 4 + 1 ] = -src[ col * 4 + 1 ];
	}
}

#if 0
/*
=============
RB_ClearColor

=============
*/
void	RB_ClearColor(const void *data)
{
	const setBufferCommand_t	*cmd;

	cmd = (const setBufferCommand_t *)data;

	// clear screen for debugging
	// automatically enable this with several other debug tools
	// that might leave unrendered portions of the screen
	if (r_clear.GetFloat() || idStr::Length(r_clear.GetString()) != 1 || r_lockSurfaces.GetBool() || r_singleArea.GetBool() || r_showOverDraw.GetBool()) {
		float c[3];

		if (sscanf(r_clear.GetString(), "%f %f %f", &c[0], &c[1], &c[2]) == 3) {
			qglClearColor(c[0], c[1], c[2], 1);
		} else if (r_clear.GetInteger() == 2) {
			qglClearColor(0.0f, 0.0f,  0.0f, 1.0f);
		} else if (r_showOverDraw.GetBool()) {
			qglClearColor(1.0f, 1.0f, 1.0f, 1.0f);
		} else {
			qglClearColor(0.4f, 0.0f, 0.25f, 1.0f);
		}

		qglClear(GL_COLOR_BUFFER_BIT);
	}
}

void R_AddClearColorCmd(void)
{
	setBufferCommand_t *cmd;

	//
	// draw buffer stuff
	//
	cmd = (setBufferCommand_t *)R_GetCommandBuffer(sizeof(*cmd));
	cmd->commandId = RC_CLEAR_COLOR;
}
#endif

void RB_RenderDepthToColor_VK(bool notPack)
{
	VKStateAttrib_t attrib;
    R_VK_DumpState(&attrib, SAT_STATIC);
    qglDisable(GL_STENCIL_TEST);
    qglDisable(GL_DEPTH_TEST);
    qglDepthMask(GL_FALSE);
    qglDisable(GL_BLEND);

    GL_UseProgram(&depthToColorShader);

	depthStencilRenderer.Blit(GL_DEPTH_BUFFER_BIT);

    GL_SelectTextureNoClient(0);
	depthStencilRenderer.BindDepth();

    float tcw, tch;
    if(depthStencilRenderer.Width() == depthStencilRenderer.UploadWidth())
        tcw = 1.0f;
    else
        tcw = (float)depthStencilRenderer.Width() / (float)depthStencilRenderer.UploadWidth();
    if(depthStencilRenderer.Height() == depthStencilRenderer.UploadHeight())
        tch = 1.0f;
    else
        tch = (float)depthStencilRenderer.Height() / (float)depthStencilRenderer.UploadHeight();

    const float width = 1.0f;
    const float height = 1.0f;
	idDrawVert vs[4];
	vs[0].xyz[0] = 0.0f; vs[0].xyz[1] = 0.0f; vs[0].xyz[2] = 0.0f;
	vs[1].xyz[0] = 0.0f; vs[1].xyz[1] = height; vs[1].xyz[2] = 0.0f;
	vs[2].xyz[0] = width; vs[2].xyz[1] = 0.0f; vs[2].xyz[2] = 0.0f;
	vs[3].xyz[0] = width; vs[3].xyz[1] = height; vs[3].xyz[2] = 0.0f;

	vs[0].st[0] = 0.0f; vs[0].st[1] = 0.0f;
	vs[1].st[0] = 0.0f; vs[1].st[1] = tch;
	vs[2].st[0] = tcw; vs[2].st[1] = 0.0f;
	vs[3].st[0] = tcw; vs[3].st[1] = tch;

	vertexCache.BindBuffer_VK(NULL);
    GL_EnableVertexAttribArray(offsetof(shaderProgram_t, attr_Vertex));
    GL_EnableVertexAttribArray(offsetof(shaderProgram_t, attr_TexCoord));

	idDrawVert *ptr = (idDrawVert *)R_VK_VertexAttribPointer(sizeof(vs), vs);

	GL_VertexAttribPointer(offsetof(shaderProgram_t, attr_Vertex), 2, GL_FLOAT, false, sizeof(idDrawVert), &ptr->xyz);
	GL_VertexAttribPointer(offsetof(shaderProgram_t, attr_TexCoord), 2, GL_FLOAT, false, sizeof(idDrawVert), &ptr->st);

    GLfloat	mvp[16];
    esMatrixLoadIdentity((ESMatrix *)mvp);
	esOrtho((ESMatrix *)mvp, 0.0f, 1.0f, 0.0f, 1.0f, -1.0f, 1.0f);
	float vk_mvpMatrix[16];
	R_VK_ClipSpaceZAndFlipY(vk_mvpMatrix, mvp);
    esMatrixTranspose((ESMatrix *)mvp);
    GL_UniformMatrix4fv(SHADER_PARM_ADDR(modelViewProjectionMatrix), vk_mvpMatrix);

    GL_Uniform1i(SHADER_PARMS_ADDR(u_uniformParm, 0), int(notPack));

    qglDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    GL_DisableVertexAttribArray(offsetof(shaderProgram_t, attr_Vertex));
    GL_DisableVertexAttribArray(offsetof(shaderProgram_t, attr_TexCoord));

    GL_UseProgram(NULL);

	R_VK_RestoreState(&attrib, SAT_NONE);
}

void RB_RenderStencilToColor_VK(bool comp)
{
	VKStateAttrib_t attrib;
    R_VK_DumpState(&attrib, SAT_STATIC);
    qglDisable(GL_STENCIL_TEST);
    qglDisable(GL_DEPTH_TEST);
    qglDepthMask(GL_FALSE);
    qglDisable(GL_BLEND);

    GL_UseProgram(&stencilToColorShader);

	depthStencilRenderer.Blit(GL_STENCIL_BUFFER_BIT);

    GL_SelectTextureNoClient(0);
	depthStencilRenderer.BindStencil();

    float tcw, tch;
    if(depthStencilRenderer.Width() == depthStencilRenderer.UploadWidth())
        tcw = 1.0f;
    else
        tcw = (float)depthStencilRenderer.Width() / (float)depthStencilRenderer.UploadWidth();
    if(depthStencilRenderer.Height() == depthStencilRenderer.UploadHeight())
        tch = 1.0f;
    else
        tch = (float)depthStencilRenderer.Height() / (float)depthStencilRenderer.UploadHeight();

    const float width = 1.0f;
    const float height = 1.0f;
	idDrawVert vs[4];
	vs[0].xyz[0] = 0.0f; vs[0].xyz[1] = 0.0f; vs[0].xyz[2] = 0.0f;
	vs[1].xyz[0] = 0.0f; vs[1].xyz[1] = height; vs[1].xyz[2] = 0.0f;
	vs[2].xyz[0] = width; vs[2].xyz[1] = 0.0f; vs[2].xyz[2] = 0.0f;
	vs[3].xyz[0] = width; vs[3].xyz[1] = height; vs[3].xyz[2] = 0.0f;

	vs[0].st[0] = 0.0f; vs[0].st[1] = 0.0f;
	vs[1].st[0] = 0.0f; vs[1].st[1] = tch;
	vs[2].st[0] = tcw; vs[2].st[1] = 0.0f;
	vs[3].st[0] = tcw; vs[3].st[1] = tch;

	vertexCache.BindBuffer_VK(NULL);
    GL_EnableVertexAttribArray(offsetof(shaderProgram_t, attr_Vertex));
    GL_EnableVertexAttribArray(offsetof(shaderProgram_t, attr_TexCoord));

	idDrawVert *ptr = (idDrawVert *)R_VK_VertexAttribPointer(sizeof(vs), vs);

	GL_VertexAttribPointer(offsetof(shaderProgram_t, attr_Vertex), 2, GL_FLOAT, false, sizeof(idDrawVert), &ptr->xyz);
	GL_VertexAttribPointer(offsetof(shaderProgram_t, attr_TexCoord), 2, GL_FLOAT, false, sizeof(idDrawVert), &ptr->st);

    GLfloat	mvp[16];
    esMatrixLoadIdentity((ESMatrix *)mvp);
	esOrtho((ESMatrix *)mvp, 0.0f, 1.0f, 0.0f, 1.0f, -1.0f, 1.0f);
	float vk_mvpMatrix[16];
	R_VK_ClipSpaceZAndFlipY(vk_mvpMatrix, mvp);
    esMatrixTranspose((ESMatrix *)mvp);
    GL_UniformMatrix4fv(SHADER_PARM_ADDR(modelViewProjectionMatrix), vk_mvpMatrix);

    GL_Uniform1i(SHADER_PARMS_ADDR(u_uniformParm, 0), comp);

    qglDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    GL_DisableVertexAttribArray(offsetof(shaderProgram_t, attr_Vertex));
    GL_DisableVertexAttribArray(offsetof(shaderProgram_t, attr_TexCoord));

    GL_UseProgram(NULL);

	R_VK_RestoreState(&attrib, SAT_NONE);
}