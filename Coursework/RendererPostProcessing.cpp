#include "Renderer.h"
#include "RendererShared.h"

bool Renderer::CreatePostProcessing() {
    bloomExtractShader = new Shader(
        "PostVertex.glsl",
        "BloomExtractFragment.glsl");

    bloomBlurShader = new Shader(
        "PostVertex.glsl",
        "BloomBlurFragment.glsl");

    postCompositeShader = new Shader(
        "PostVertex.glsl",
        "PostCompositeFragment.glsl");

    if (!bloomExtractShader->LoadSuccess() ||
        !bloomBlurShader->LoadSuccess() ||
        !postCompositeShader->LoadSuccess()) {

        std::cerr << "Post-processing shader error.\n";
        return false;
    }

    BindShader(bloomExtractShader);

    glUniform1i(
        glGetUniformLocation(
            bloomExtractShader->GetProgram(), "sceneTex"),
        0);

    glUniform1f(
        glGetUniformLocation(
            bloomExtractShader->GetProgram(), "threshold"),
        0.80f);

    BindShader(bloomBlurShader);

    glUniform1i(
        glGetUniformLocation(
            bloomBlurShader->GetProgram(), "sourceTex"),
        0);

    blurStepLocation = glGetUniformLocation(
        bloomBlurShader->GetProgram(), "texelStep");

    BindShader(postCompositeShader);

    glUniform1i(
        glGetUniformLocation(
            postCompositeShader->GetProgram(), "sceneTex"),
        0);

    glUniform1i(
        glGetUniformLocation(
            postCompositeShader->GetProgram(), "bloomTex"),
        1);

    glUniform1f(
        glGetUniformLocation(
            postCompositeShader->GetProgram(), "bloomStrength"),
        0.20f);

    compositeBloomLocation = glGetUniformLocation(
        postCompositeShader->GetProgram(), "useBloom");

    compositeColourLocation = glGetUniformLocation(
        postCompositeShader->GetProgram(), "useColourCorrection");

    glGenVertexArrays(1, &postVAO);

    glGenFramebuffers(1, &sceneFBO);
    glGenTextures(1, &sceneColourTexture);
    glGenRenderbuffers(1, &sceneDepthBuffer);

    glGenFramebuffers(2, bloomFBO);
    glGenTextures(2, bloomTextures);

    return ResizePostTargets();
}

bool Renderer::ResizePostTargets() {
    if (postWidth == width && postHeight == height) {
        return postTargetsValid;
    }

    postWidth = width;
    postHeight = height;

    bloomWidth = std::max(1, width / 2);
    bloomHeight = std::max(1, height / 2);

    glActiveTexture(GL_TEXTURE0);

    auto allocateColour = [](GLuint texture, int w, int h) {
        glBindTexture(GL_TEXTURE_2D, texture);

        glTexImage2D(
            GL_TEXTURE_2D, 0, GL_RGBA16F,
            w, h, 0,
            GL_RGBA, GL_FLOAT, nullptr);

        glTexParameteri(
            GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

        glTexParameteri(
            GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        glTexParameteri(
            GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);

        glTexParameteri(
            GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        };

    allocateColour(
        sceneColourTexture, postWidth, postHeight);

    glBindRenderbuffer(GL_RENDERBUFFER, sceneDepthBuffer);

    glRenderbufferStorage(
        GL_RENDERBUFFER,
        GL_DEPTH_COMPONENT24,
        postWidth,
        postHeight);

    glBindFramebuffer(GL_FRAMEBUFFER, sceneFBO);

    glFramebufferTexture2D(
        GL_FRAMEBUFFER,
        GL_COLOR_ATTACHMENT0,
        GL_TEXTURE_2D,
        sceneColourTexture,
        0);

    glFramebufferRenderbuffer(
        GL_FRAMEBUFFER,
        GL_DEPTH_ATTACHMENT,
        GL_RENDERBUFFER,
        sceneDepthBuffer);

    glDrawBuffer(GL_COLOR_ATTACHMENT0);

    postTargetsValid =
        glCheckFramebufferStatus(GL_FRAMEBUFFER) ==
        GL_FRAMEBUFFER_COMPLETE;

    for (int i = 0; i < 2; ++i) {
        allocateColour(
            bloomTextures[i], bloomWidth, bloomHeight);

        glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[i]);

        glFramebufferTexture2D(
            GL_FRAMEBUFFER,
            GL_COLOR_ATTACHMENT0,
            GL_TEXTURE_2D,
            bloomTextures[i],
            0);

        glDrawBuffer(GL_COLOR_ATTACHMENT0);

        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) !=
            GL_FRAMEBUFFER_COMPLETE) {

            postTargetsValid = false;
        }
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);

    if (!postTargetsValid) {
        std::cerr << "Post-processing framebuffer error.\n";
    }

    return postTargetsValid;
}

void Renderer::DestroyPostProcessing() {
    delete bloomExtractShader;
    delete bloomBlurShader;
    delete postCompositeShader;

    glDeleteVertexArrays(1, &postVAO);

    glDeleteFramebuffers(1, &sceneFBO);
    glDeleteFramebuffers(2, bloomFBO);

    glDeleteTextures(1, &sceneColourTexture);
    glDeleteTextures(2, bloomTextures);

    glDeleteRenderbuffers(1, &sceneDepthBuffer);
}

void Renderer::DrawPostProcessing() {

    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);

    glBindVertexArray(postVAO);

    int source = 0;

    if (bloomEnabled) {

        glViewport(0, 0, bloomWidth, bloomHeight);
        glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[0]);

        BindShader(bloomExtractShader);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, sceneColourTexture);

        glDrawArrays(GL_TRIANGLES, 0, 3);

        BindShader(bloomBlurShader);

        for (int pass = 0; pass < 6; ++pass) {
            const int destination = 1 - source;

            glBindFramebuffer(
                GL_FRAMEBUFFER, bloomFBO[destination]);

            glBindTexture(
                GL_TEXTURE_2D, bloomTextures[source]);

            glUniform2f(
                blurStepLocation,
                pass % 2 == 0 ? 1.0f / bloomWidth : 0.0f,
                pass % 2 == 0 ? 0.0f : 1.0f / bloomHeight);

            glDrawArrays(GL_TRIANGLES, 0, 3);

            source = destination;
        }
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, width, height);

    BindShader(postCompositeShader);

    glUniform1i(
        compositeBloomLocation,
        bloomEnabled ? 1 : 0);

    glUniform1i(
        compositeColourLocation,
        colourCorrectionEnabled ? 1 : 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneColourTexture);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, bloomTextures[source]);

    glDrawArrays(GL_TRIANGLES, 0, 3);

    glBindTexture(GL_TEXTURE_2D, 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);

    glBindVertexArray(0);

    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    BindShader(basicShader);
}
