from pathlib import Path
import sys
p=Path(sys.argv[1])/"Context.cpp"
s=p.read_text()
s=s.replace("void glPaintPanel(const PanelJob& job,", """// Rain WebGL adapter: complete dummy texture for inactive samplers.
static GLuint rainDummyTex = 0;
static GLuint rainCompleteTexture(GLuint t) {
    if (t) return t;
    if (!rainDummyTex) {
        const unsigned char pixel[4] = {0,0,0,0};
        glGenTextures(1,&rainDummyTex);
        glBindTexture(GL_TEXTURE_2D,rainDummyTex);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    }
    return rainDummyTex;
}

void glPaintPanel(const PanelJob& job,""",1)
old="glBindTexture(GL_TEXTURE_2D, useGather ? g_gatherTexture[1] : 0);"
assert old in s and "rainCompleteTexture" in s
s=s.replace(old,"glBindTexture(GL_TEXTURE_2D, rainCompleteTexture(useGather ? g_gatherTexture[1] : 0));",1)
old="glBindTexture(GL_TEXTURE_2D, sceneTexture);"
assert old in s
# Limit replacement to panel paint, not any earlier operation.
a=s.index("void glPaintPanel(const PanelJob& job,")
s=s[:a]+s[a:].replace(old,"glBindTexture(GL_TEXTURE_2D, rainCompleteTexture(sceneTexture));",1)
# Unbind texture units which may still reference the blur render targets.
# WebGL validates framebuffer feedback loops more strictly than native GLES.
old = "    const GLboolean hadScissor = glIsEnabled(GL_SCISSOR_TEST);\n    const GLboolean hadBlend = glIsEnabled(GL_BLEND);"
new = """    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindSampler(1, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glBindSampler(0, 0);

""" + old
assert old in s
s = s.replace(old, new, 1)
# Keep read/draw target explicit and avoid stale attachments during blur.
old = "    glBindFramebuffer(GL_FRAMEBUFFER, g_gatherFbo[0]);"
assert old in s
s = s.replace(old, """    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindFramebuffer(GL_FRAMEBUFFER, g_gatherFbo[0]);""", 1)
old = """    glBindFramebuffer(GL_FRAMEBUFFER, g_gatherFbo[1]);
    glViewport(0, 0, fboW, fboH);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, g_gatherTexture[0]);"""
assert old in s
s = s.replace(old, """    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, g_gatherTexture[0]);
    glBindFramebuffer(GL_FRAMEBUFFER, g_gatherFbo[1]);
    glViewport(0, 0, fboW, fboH);""",1)
# On the default panel pass, explicitly reset both samplers and ensure all inputs are complete.
p.write_text(s)
