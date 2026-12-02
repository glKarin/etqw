#include "../idlib/precompiled.h"
#pragma hdrstop

#include "../tr_local.h"

void R_VK_DepthStencilImageToAttachment(VKImage_t *image)
{
	const VkImageLayout attachmentLayout = image->attachmentLayout;

	if(image->layout == attachmentLayout)
		return;

	const VkImageLayout samplerLayout = image->samplerLayout;
    assert(image->layout == VK_IMAGE_LAYOUT_UNDEFINED || image->layout == samplerLayout);

    VkCommandBuffer cmd = vk_context.currentFrameCommandBuffer;

    const VkImageAspectFlags aspectFlags = image->aspectFlags;

    VkImageSubresourceRange subresourceRange;
    VKZERO(subresourceRange);
    subresourceRange.aspectMask = aspectFlags;
    subresourceRange.baseMipLevel = 0;
    subresourceRange.levelCount = 1;
    subresourceRange.baseArrayLayer = 0;
    subresourceRange.layerCount = image->layers;

    VkImageMemoryBarrier imageMemoryBarrier;
    VKZERO(imageMemoryBarrier);
    imageMemoryBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    imageMemoryBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    imageMemoryBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    imageMemoryBarrier.image = image->image;
    imageMemoryBarrier.subresourceRange = subresourceRange;
    imageMemoryBarrier.srcAccessMask = image->layout == samplerLayout ? VK_ACCESS_SHADER_READ_BIT : 0;
    imageMemoryBarrier.dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    imageMemoryBarrier.oldLayout = image->layout;
    imageMemoryBarrier.newLayout = attachmentLayout;

    vkCmdPipelineBarrier(cmd,
        image->layout == samplerLayout ? VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT : VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                         VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT, 0, 0, NULL, 0,
                         NULL, 1, &imageMemoryBarrier);
    image->layout = attachmentLayout;
}

void R_VK_DepthStencilImageToSampler(VKImage_t *image)
{
	const VkImageLayout samplerLayout = image->samplerLayout;

    if(image->layout == samplerLayout)
        return;

	const VkImageLayout attachmentLayout = image->attachmentLayout;

    assert(image->layout == VK_IMAGE_LAYOUT_UNDEFINED || image->layout == attachmentLayout);

    VkCommandBuffer cmd = vk_context.currentFrameCommandBuffer;

	const VkImageAspectFlags aspectFlags = image->aspectFlags;

    VkImageSubresourceRange subresourceRange;
    VKZERO(subresourceRange);
    subresourceRange.aspectMask = aspectFlags;
    subresourceRange.baseMipLevel = 0;
    subresourceRange.levelCount = 1;
    subresourceRange.baseArrayLayer = 0;
    subresourceRange.layerCount = image->layers;

    VkImageMemoryBarrier imageMemoryBarrier;
    VKZERO(imageMemoryBarrier);
    imageMemoryBarrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    imageMemoryBarrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    imageMemoryBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    imageMemoryBarrier.image = image->image;
    imageMemoryBarrier.subresourceRange = subresourceRange;
    imageMemoryBarrier.srcAccessMask = image->layout == attachmentLayout ? VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT : 0;
    imageMemoryBarrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    imageMemoryBarrier.oldLayout = image->layout;
    imageMemoryBarrier.newLayout = samplerLayout;

    vkCmdPipelineBarrier(cmd,
        image->layout == attachmentLayout ? VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT : VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                         VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, NULL, 0,
                         NULL, 1, &imageMemoryBarrier);
    image->layout = samplerLayout;
}

void idFramebuffer::Bind_VK()
{
}

void idFramebuffer::Unbind_VK()
{
}

void idFramebuffer::BindDirectly_VK()
{
}

void idFramebuffer::UnbindDirectly_VK()
{
}

void idFramebuffer::AttachImage2D_VK( int target, const idImage* image, int index )
{
}

void idFramebuffer::AttachImageDepth_VK( const idImage* image )
{
}

void idFramebuffer::AttachImageDepthStencil_VK( const idImage* image )
{
}

void idFramebuffer::AttachImageDepthLayer_VK( const idImage* image, int layer )
{
	vk_framebuffer.depthStencilImage = image->vk_image;
	vk_framebuffer.layer = layer;
}

void idFramebuffer::AttachImage2DLayer_VK( const idImage* image, int layer )
{
}

void idFramebuffer::AttachImage2D_VK( const idImage* image )
{
}

void idFramebuffer::AttachImageDepthSide_VK( const idImage* image, int side )
{
}

void idFramebuffer::AttachImage2DSide_VK( const idImage* image, int side )
{
}

void idFramebuffer::Reset_VK( void )
{
	VKZERO(vk_framebuffer);
    vk_framebuffer.layer = -1;
}

void idFramebuffer::SetClear_VK(bool on)
{
    vk_framebuffer.clear = on;
}

void idFramebuffer::BeginRenderPass_VK()
{
    if (vk_framebuffer.layer < 0)
        return;

	vk_framebuffer.stage = vk_framebuffer.clear ? RSS_CLEAR_OR_DONT_CARE : RSS_LOAD;

    CreateFramebuffer_VK();

    if (vk_context.inCommandRecording)
    {
        if (!vk_framebuffer.renderPassBegin)
        {
            VKRenderFramebufferStage_t *stage = &vk_framebuffer.framebuffers[vk_framebuffer.stage];

            VkClearValue clearValues[2];
            VKARRZERO(clearValues);
			int numClearValues = 0;

            if (vk_framebuffer.colorImage)
            {
                clearValues[numClearValues].color.float32[0] = 1.0f;
                clearValues[numClearValues].color.float32[1] = 1.0f;
                clearValues[numClearValues].color.float32[2] = 1.0f;
                clearValues[numClearValues].color.float32[3] = 1.0f;
				numClearValues++;
            }
            if (vk_framebuffer.depthStencilImage)
            {
                clearValues[numClearValues].depthStencil.depth = 1.0f;
                clearValues[numClearValues].depthStencil.stencil = 128;
				numClearValues++;
            }

            VkRenderPassBeginInfo renderPassBeginInfo;
            VKZERO(renderPassBeginInfo);
            renderPassBeginInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;

            renderPassBeginInfo.renderPass = stage->renderPass->renderPass;
            renderPassBeginInfo.framebuffer = stage->framebuffer[vk_framebuffer.layer]->framebuffer;

            renderPassBeginInfo.clearValueCount = numClearValues;
            renderPassBeginInfo.pClearValues = clearValues;
            renderPassBeginInfo.renderArea.offset.x = 0;
            renderPassBeginInfo.renderArea.offset.y = 0;
            renderPassBeginInfo.renderArea.extent.width = width;
            renderPassBeginInfo.renderArea.extent.height = height;

            vkCmdBeginRenderPass(vk_context.currentFrameCommandBuffer, &renderPassBeginInfo, VK_SUBPASS_CONTENTS_INLINE);
			stage->renderPass->start = true;

			R_VK_SetRenderPass(stage->renderPass, width, height);
            vk_framebuffer.renderPassBegin = true;
        }
    }
}

void idFramebuffer::EndRenderPass_VK()
{
    if (vk_framebuffer.layer < 0 || !vk_framebuffer.framebuffers[vk_framebuffer.stage].framebuffer[vk_framebuffer.layer])
        return;

    if (vk_context.inCommandRecording)
    {
        if (vk_framebuffer.renderPassBegin)
        {
            vkCmdEndRenderPass(vk_context.currentFrameCommandBuffer);
			R_VK_SetRenderPass(NULL, 0, 0);
			VKRenderFramebufferStage_t *stage = &vk_framebuffer.framebuffers[vk_framebuffer.stage];
			stage->renderPass->start = false;
            vk_framebuffer.renderPassBegin = false;
        }
    }
}

void idFramebuffer::CreateFramebuffer_VK( void )
{
    VkResult result;

    assert(vk_framebuffer.layer >= 0 && vk_framebuffer.layer < 6);

    VKRenderFramebufferStage_t *stage = &vk_framebuffer.framebuffers[vk_framebuffer.stage];

    if (!stage->framebuffer[vk_framebuffer.layer])
	{
		VK_AllocFramebuffer(&stage->framebuffer[vk_framebuffer.layer]);

		if (!stage->renderPass)
		{
			if (vk_framebuffer.colorImage)
				stage->renderPass = R_VK_GetRenderPass(vk_framebuffer.clear ? RST_MAIN_CLEAR : RST_MAIN_LOAD);
			else
				stage->renderPass = R_VK_GetRenderPass(vk_framebuffer.clear ? RST_SHADOW_MAPPING_CLEAR : RST_SHADOW_MAPPING_LOAD);
		}

		VkImageView attachments[2];
		int numAttachments = 0;

		if (vk_framebuffer.colorImage)
			attachments[numAttachments++] = vk_framebuffer.colorImage->imageView;
		if (vk_framebuffer.depthStencilImage)
			attachments[numAttachments++] = vk_framebuffer.depthStencilImage->layerImageViews[vk_framebuffer.layer];

		VkFramebufferCreateInfo createInfo;
		VKZERO(createInfo);
		createInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
		createInfo.renderPass = stage->renderPass->renderPass; // 渲染通道
		createInfo.attachmentCount = numAttachments; // 帧缓冲区附件数量
		createInfo.pAttachments = attachments; // 帧缓冲区附件
		createInfo.width = width; // 宽度
		createInfo.height = height; // 高度
		createInfo.layers = 1;

		result = vkCreateFramebuffer(vk_context.device, &createInfo, VK_GetAllocator(), &stage->framebuffer[vk_framebuffer.layer]->framebuffer);
		HANDLE_VK_ERROR_EXIT(result, "vkCreateFramebuffer");
		VKDEBUG_SET_NAME(VK_OBJECT_TYPE_FRAMEBUFFER, (uint64_t)stage->framebuffer[vk_framebuffer.layer]->framebuffer, "framebuffer_%s_%s::framebuffer_%d", fboName.c_str(), vk_framebuffer.clear ? "clear" : "load", vk_framebuffer.layer);
	}

	if (vk_framebuffer.depthStencilImage)
	{
		stage->framebuffer[vk_framebuffer.layer]->depthStencilImage = *vk_framebuffer.depthStencilImage;
	}
	if (vk_framebuffer.colorImage)
	{
		stage->framebuffer[vk_framebuffer.layer]->image = *vk_framebuffer.colorImage;
	}
}

void idFramebuffer::BeginRendering_VK()
{
	//if (vk_context.inRenderFrame && vk_context.inCommandRecording)
    {
		R_VK_EndMainRenderPass();

		if(vk_framebuffer.depthStencilImage)
			R_VK_DepthStencilImageToAttachment(vk_framebuffer.depthStencilImage);
    }
}

void idFramebuffer::EndRendering_VK()
{
	//if (vk_context.inRenderFrame && vk_context.inCommandRecording)
	{
		vk_framebuffer.layer = -1;

		if(vk_framebuffer.depthStencilImage)
			R_VK_DepthStencilImageToSampler(vk_framebuffer.depthStencilImage);
		R_VK_BeginMainRenderPass();
	}
}
