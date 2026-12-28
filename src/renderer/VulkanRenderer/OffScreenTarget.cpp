#include "OffscreenTarget.h"

#include <array>
#include <vector>

#include "VulkanDevice.h"
#include "VulkanException.h"
#include "../common/RendererException.h"

OffscreenTarget::OffscreenTarget(VulkanDevice& device, const OffscreenDesc& desc)
    : device(device), desc(desc)
{
    validate(desc);
    try {
        create();
    } catch (...) {
        destroy();
        throw;
    }
}

void OffscreenTarget::validate(const OffscreenDesc& d) const
{
    if (d.extent.width == 0 || d.extent.height == 0)
        throw UsageError("OffscreenTarget: el tamaño no puede ser 0");

    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(device.getPhysicalDevice(), &props);
    VkSampleCountFlags supported = props.limits.framebufferColorSampleCounts;
    if (d.depth) supported &= props.limits.framebufferDepthSampleCounts;
    if (!(supported & d.samples))
        throw UsageError("OffscreenTarget: la GPU no soporta ese numero de samples");
}

void OffscreenTarget::resize(VkExtent2D newExtent)
{
    if (newExtent.width == 0 || newExtent.height == 0) return;   // ventana minimizada
    OffscreenDesc d = desc;
    d.extent = newExtent;
    rebuild(d);
}

void OffscreenTarget::setSamples(VkSampleCountFlagBits newSamples)
{
    OffscreenDesc d = desc;
    d.samples = newSamples;
    rebuild(d);
}

void OffscreenTarget::rebuild(const OffscreenDesc& newDesc)
{
    validate(newDesc);                 // si falla, el target actual queda intacto
    VK_CHECK(vkDeviceWaitIdle(device.getDevice()));
    destroy();
    desc = newDesc;
    create();                          // un fallo aqui es fatal; el destructor limpia
}

void OffscreenTarget::create()
{

    constexpr VkImageUsageFlags attachmentColor = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    constexpr VkImageUsageFlags sampledColor = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;

    createAttachment(color, desc.colorFormat, desc.samples,
                     multisampled() ? attachmentColor : sampledColor,
                     VK_IMAGE_ASPECT_COLOR_BIT);
    if (multisampled())
        createAttachment(resolve, desc.colorFormat, VK_SAMPLE_COUNT_1_BIT,
                         sampledColor, VK_IMAGE_ASPECT_COLOR_BIT);
    if (desc.depth) {
        VkImageUsageFlags depthUsage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
        if (desc.sampledDepth) depthUsage |= VK_IMAGE_USAGE_SAMPLED_BIT;
        createAttachment(depth, findDepthFormat(), desc.samples, depthUsage,
                         VK_IMAGE_ASPECT_DEPTH_BIT);
    }
    createRenderPass();

    // Mismo orden que en el render pass: color, depth, resolve
    std::vector<VkImageView> views{ color.view };
    if (desc.depth) views.push_back(depth.view);
    if (multisampled()) views.push_back(resolve.view);

    VkFramebufferCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
    info.renderPass = pass;
    info.attachmentCount = static_cast<uint32_t>(views.size());
    info.pAttachments = views.data();
    info.width = desc.extent.width;
    info.height = desc.extent.height;
    info.layers = 1;
    VK_CHECK(vkCreateFramebuffer(device.getDevice(), &info, nullptr, &fb));

    linear = createSampler(VK_FILTER_LINEAR);
    nearest = createSampler(VK_FILTER_NEAREST);   // el depth no garantiza filtrado lineal
}

void OffscreenTarget::destroy() noexcept
{
    const VkDevice dev = device.getDevice();
    // vkDestroy* ignora VK_NULL_HANDLE: no hacen falta ifs
    vkDestroyFramebuffer(dev, fb, nullptr);       fb = VK_NULL_HANDLE;
    vkDestroyRenderPass(dev, pass, nullptr);      pass = VK_NULL_HANDLE;
    vkDestroySampler(dev, linear, nullptr);       linear = VK_NULL_HANDLE;
    vkDestroySampler(dev, nearest, nullptr);      nearest = VK_NULL_HANDLE;
    destroyAttachment(color);
    destroyAttachment(resolve);
    destroyAttachment(depth);
}

void OffscreenTarget::createAttachment(Attachment& a, VkFormat format, VkSampleCountFlagBits samples,
                                       VkImageUsageFlags usage, VkImageAspectFlags aspect)
{
    const VkDevice dev = device.getDevice();
    a.format = format;

    VkImageCreateInfo image{};
    image.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    image.imageType = VK_IMAGE_TYPE_2D;
    image.format = format;
    image.extent = { desc.extent.width, desc.extent.height, 1 };
    image.mipLevels = 1;
    image.arrayLayers = 1;
    image.samples = samples;
    image.tiling = VK_IMAGE_TILING_OPTIMAL;
    image.usage = usage;
    image.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    image.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    VK_CHECK(vkCreateImage(dev, &image, nullptr, &a.image));

    VkMemoryRequirements req;
    vkGetImageMemoryRequirements(dev, a.image, &req);
    VkMemoryAllocateInfo alloc{};
    alloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc.allocationSize = req.size;
    alloc.memoryTypeIndex = device.findMemoryType(req.memoryTypeBits,
                                                  VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    VK_CHECK(vkAllocateMemory(dev, &alloc, nullptr, &a.memory));
    VK_CHECK(vkBindImageMemory(dev, a.image, a.memory, 0));

    VkImageViewCreateInfo view{};
    view.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view.image = a.image;
    view.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view.format = format;
    view.subresourceRange = { aspect, 0, 1, 0, 1 };
    VK_CHECK(vkCreateImageView(dev, &view, nullptr, &a.view));
}

void OffscreenTarget::destroyAttachment(Attachment& a) noexcept
{
    const VkDevice dev = device.getDevice();
    vkDestroyImageView(dev, a.view, nullptr);
    vkDestroyImage(dev, a.image, nullptr);
    vkFreeMemory(dev, a.memory, nullptr);
    a = {};
}

void OffscreenTarget::createRenderPass()
{
    std::vector<VkAttachmentDescription> attachments;
    auto add = [&](VkFormat format, VkSampleCountFlagBits samples, VkAttachmentLoadOp load,
                   VkAttachmentStoreOp store, VkImageLayout finalLayout) {
        VkAttachmentDescription a{};
        a.format = format;
        a.samples = samples;
        a.loadOp = load;
        a.storeOp = store;
        a.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        a.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        a.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        a.finalLayout = finalLayout;
        attachments.push_back(a);
        return static_cast<uint32_t>(attachments.size() - 1);
    };

    const VkAttachmentReference colorRef{
        add(color.format, desc.samples, VK_ATTACHMENT_LOAD_OP_CLEAR,
            multisampled() ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE,
            multisampled() ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
                           : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL),
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };

    VkAttachmentReference depthRef{};
    if (desc.depth) {
        depthRef = {
            add(depth.format, desc.samples, VK_ATTACHMENT_LOAD_OP_CLEAR,
                desc.sampledDepth ? VK_ATTACHMENT_STORE_OP_STORE : VK_ATTACHMENT_STORE_OP_DONT_CARE,
                desc.sampledDepth ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL
                                  : VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL),
            VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL };
    }

    VkAttachmentReference resolveRef{};
    if (multisampled()) {
        resolveRef = {
            add(resolve.format, VK_SAMPLE_COUNT_1_BIT, VK_ATTACHMENT_LOAD_OP_DONT_CARE,
                VK_ATTACHMENT_STORE_OP_STORE, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL),
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
    }

    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorRef;
    subpass.pDepthStencilAttachment = desc.depth ? &depthRef : nullptr;
    subpass.pResolveAttachments = multisampled() ? &resolveRef : nullptr;

    constexpr VkPipelineStageFlags writeStages =
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    constexpr VkAccessFlags writes =
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

    std::array<VkSubpassDependency, 2> deps{};
    // Esperar a que el frame anterior termine de leer y escribir estas imagenes
    deps[0].srcSubpass = VK_SUBPASS_EXTERNAL;
    deps[0].dstSubpass = 0;
    deps[0].srcStageMask = writeStages | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    deps[0].srcAccessMask = writes;
    deps[0].dstStageMask = writeStages | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
    deps[0].dstAccessMask = writes | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
    // Que la pasada siguiente vea las escrituras al samplear
    deps[1].srcSubpass = 0;
    deps[1].dstSubpass = VK_SUBPASS_EXTERNAL;
    deps[1].srcStageMask = writeStages;
    deps[1].srcAccessMask = writes;
    deps[1].dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    deps[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

    VkRenderPassCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    info.attachmentCount = static_cast<uint32_t>(attachments.size());
    info.pAttachments = attachments.data();
    info.subpassCount = 1;
    info.pSubpasses = &subpass;
    info.dependencyCount = static_cast<uint32_t>(deps.size());
    info.pDependencies = deps.data();
    VK_CHECK(vkCreateRenderPass(device.getDevice(), &info, nullptr, &pass));
}

VkSampler OffscreenTarget::createSampler(VkFilter filter) const
{
    VkSamplerCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    info.magFilter = filter;
    info.minFilter = filter;
    info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    VkSampler sampler = VK_NULL_HANDLE;
    VK_CHECK(vkCreateSampler(device.getDevice(), &info, nullptr, &sampler));
    return sampler;
}

VkFormat OffscreenTarget::findDepthFormat() const
{
    VkFormatFeatureFlags needed = VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT;
    if (desc.sampledDepth) needed |= VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;

    for (VkFormat f : { VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT,
                        VK_FORMAT_D24_UNORM_S8_UINT }) {
        VkFormatProperties props;
        vkGetPhysicalDeviceFormatProperties(device.getPhysicalDevice(), f, &props);
        if ((props.optimalTilingFeatures & needed) == needed) return f;
    }
    throw VulkanException("No hay formato de depth soportado", __FILE__, __LINE__);
}
