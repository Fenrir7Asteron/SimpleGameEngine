#include "InputBindingUtils.h"
#include "Vertex.h"

namespace RenderAPI::Vulkan
{
    GAMEFRAMEWORK_API vk::VertexInputBindingDescription InputBindingUtils::GetBindingDescription()
    {
        return { .binding = 0, .stride = sizeof(Vertex), .inputRate = vk::VertexInputRate::eVertex };
    }

    GAMEFRAMEWORK_API std::array<vk::VertexInputAttributeDescription, 4> InputBindingUtils::GetAttributeDescriptions()
    {
        return { 
            {
               {.location = 0, .binding = 0, .format = vk::Format::eR32G32B32A32Sfloat, 
                .offset = offsetof(Vertex, pos)},
               {.location = 1, .binding = 0, .format = vk::Format::eR32G32B32A32Sfloat,
               .offset = offsetof(Vertex, col)},
               {.location = 2, .binding = 0, .format = vk::Format::eR32G32B32A32Sfloat,
               .offset = offsetof(Vertex, n)},
               {.location = 3, .binding = 0, .format = vk::Format::eR32G32B32A32Sfloat,
               .offset = offsetof(Vertex, tex)},
            }
        };
    }
}