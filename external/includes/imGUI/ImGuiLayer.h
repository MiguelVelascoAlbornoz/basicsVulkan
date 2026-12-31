//
// Created by Miguel on 31/12/2026.
//

#ifndef BASICSVULKAN_IMGUILAYER_H
#define BASICSVULKAN_IMGUILAYER_H

class Renderer;

class ImGuiLayer {
public:
    explicit ImGuiLayer(Renderer& renderer);  // CreateContext, ImGui_ImplVulkan_Init y overlay
    ~ImGuiLayer();                            // quita overlay y hace Shutdown
    void newFrame();
private:
    Renderer& renderer;
};


#endif //BASICSVULKAN_IMGUILAYER_H
