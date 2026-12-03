// Actual driver checks, called with the test's private current GL context.
void testSmaa(){
    using Gen=void(APIENTRY*)(GLsizei,GLuint*);using Bind=void(APIENTRY*)(GLenum,GLuint);
    auto gen=proc<Gen>("glGenFramebuffers"),genRbo=proc<Gen>("glGenRenderbuffers"),genSampler=proc<Gen>("glGenSamplers");
    auto bind=proc<Bind>("glBindFramebuffer"),bindRbo=proc<Bind>("glBindRenderbuffer"),bindSampler=proc<Bind>("glBindSampler");
    auto remove=proc<void(APIENTRY*)(GLsizei,const GLuint*)>("glDeleteFramebuffers");
    auto removeRbo=proc<void(APIENTRY*)(GLsizei,const GLuint*)>("glDeleteRenderbuffers");
    auto removeSampler=proc<void(APIENTRY*)(GLsizei,const GLuint*)>("glDeleteSamplers");
    auto attach=proc<void(APIENTRY*)(GLenum,GLenum,GLenum,GLuint,GLint)>("glFramebufferTexture2D");
    auto attachRbo=proc<void(APIENTRY*)(GLenum,GLenum,GLenum,GLuint)>("glFramebufferRenderbuffer");
    auto storage=proc<void(APIENTRY*)(GLenum,GLsizei,GLenum,GLsizei,GLsizei)>("glRenderbufferStorageMultisample");
    auto blit=proc<void(APIENTRY*)(GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLint,GLbitfield,GLenum)>("glBlitFramebuffer");
    auto active=proc<void(APIENTRY*)(GLenum)>("glActiveTexture");
    auto drawBuffers=proc<void(APIENTRY*)(GLsizei,const GLenum*)>("glDrawBuffers");
    auto geti=proc<void(APIENTRY*)(GLenum,GLuint,GLint*)>("glGetIntegeri_v");
    auto mask=proc<void(APIENTRY*)(GLuint,GLbitfield)>("glSampleMaski");
    GLuint frame[2]{},tex[4]{},rbo=0,samplers[3]{};gen(2,frame);glGenTextures(4,tex);genRbo(1,&rbo);genSampler(3,samplers);
    bvr::EyeResolve aa;assert(aa.initialize(nullptr));GLint maxSamples=0;glGetIntegerv(0x8D57,&maxSamples);
    unsigned changedTotal=0,uniformTotal=0;
    for(int samples:{0,2,4,8})for(int width:{64,79}){
        if(samples>maxSamples)continue;
        const int height=width-13;std::vector<unsigned char> pixels(width*height*4),result(pixels.size());
        for(int y=0;y<height;++y)for(int x=0;x<width;++x){
            const unsigned char value=x>y*1.25+7?224:32;size_t i=(y*width+x)*4;
            pixels[i]=pixels[i+1]=pixels[i+2]=value;pixels[i+3]=128;
        }
        active(0x84C0);glBindTexture(GL_TEXTURE_2D,tex[0]);glPixelStorei(GL_UNPACK_ALIGNMENT,1);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        bind(0x8D40,frame[0]);attach(0x8D40,0x8CE0,GL_TEXTURE_2D,tex[0],0);glReadBuffer(0x8CE0);glDrawBuffer(0x8CE0);
        GLuint target=frame[0];
        if(samples){
            bindRbo(0x8D41,rbo);storage(0x8D41,samples,GL_RGBA8,width,height);bind(0x8CA9,frame[1]);attachRbo(0x8CA9,0x8CE0,0x8D41,rbo);glDrawBuffer(0x8CE0);
            blit(0,0,width,height,0,0,width,height,GL_COLOR_BUFFER_BIT,GL_NEAREST);target=frame[1];
        }
        bind(0x8D40,target);glReadBuffer(GL_NONE);glDrawBuffer(0x8CE0);
        if(!samples){
            glBindTexture(GL_TEXTURE_2D,tex[3]);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,width,height,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
            attach(0x8D40,0x8CE1,GL_TEXTURE_2D,tex[3],0);const GLenum outputs[]{0x8CE0,0x8CE1};drawBuffers(2,outputs);
        }
        glViewport(2,3,17,19);glClearColor(.1f,.2f,.3f,.4f);
        for(unsigned k=0;k<3;++k){active(0x84C0+k);glBindTexture(GL_TEXTURE_2D,tex[k+1]);bindSampler(k,samplers[k]);}
        glPixelStorei(GL_UNPACK_ALIGNMENT,8);glPixelStorei(GL_UNPACK_ROW_LENGTH,100);glPixelStorei(GL_UNPACK_SKIP_ROWS,2);glPixelStorei(GL_UNPACK_SKIP_PIXELS,3);
        glEnable(GL_SCISSOR_TEST);glScissor(0,0,1,1);glEnable(0x8C89);glEnable(0x8E51);mask(0,0);
        assert(aa.drawSmaa(width,height,false)); // Warm-up must not write native source.
        GLint warmOutput=0;glGetIntegerv(0x8826,&warmOutput);assert(warmOutput==(!samples?0x8CE1:GL_NONE));
        assert(!aa.drawSmaa(0,height));assert(!aa.drawSmaa(1000000,height));
        assert(aa.drawSmaa(width,height));
        GLint value=0,rect[4]{};glGetIntegerv(0x8CA6,&value);assert(value==int(target));glGetIntegerv(0x8CAA,&value);assert(value==int(target));
        glGetIntegerv(GL_READ_BUFFER,&value);assert(value==GL_NONE);glGetIntegerv(GL_VIEWPORT,rect);assert(rect[0]==2&&rect[1]==3&&rect[2]==17&&rect[3]==19);
        glGetIntegerv(0x8826,&value);assert(value==(!samples?0x8CE1:GL_NONE));
        glGetIntegerv(0x84E0,&value);assert(value==0x84C2);
        assert(glIsEnabled(GL_SCISSOR_TEST)&&glIsEnabled(0x8C89)&&glIsEnabled(0x8E51));
        glGetIntegerv(GL_UNPACK_ROW_LENGTH,&value);assert(value==100);
        glGetIntegerv(GL_UNPACK_SKIP_ROWS,&value);assert(value==2);glGetIntegerv(GL_UNPACK_SKIP_PIXELS,&value);assert(value==3);
        for(unsigned k=0;k<3;++k){active(0x84C0+k);glGetIntegerv(GL_TEXTURE_BINDING_2D,&value);assert(value==int(tex[k+1]));geti(0x8919,k,&value);assert(value==int(samplers[k]));bindSampler(k,0);}
        glDisable(GL_SCISSOR_TEST);glDisable(0x8C89);glDisable(0x8E51);mask(0,~0u);
        glPixelStorei(GL_UNPACK_ALIGNMENT,1);glPixelStorei(GL_UNPACK_ROW_LENGTH,0);glPixelStorei(GL_UNPACK_SKIP_ROWS,0);glPixelStorei(GL_UNPACK_SKIP_PIXELS,0);
        bind(0x8CA8,target);glReadBuffer(0x8CE0);
        if(!samples){glReadBuffer(0x8CE1);glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,result.data());assert(result==pixels);glReadBuffer(0x8CE0);}
        if(samples){bind(0x8CA9,frame[0]);blit(0,0,width,height,0,0,width,height,GL_COLOR_BUFFER_BIT,GL_NEAREST);bind(0x8CA8,frame[0]);}
        glReadPixels(0,0,width,height,GL_RGBA,GL_UNSIGNED_BYTE,result.data());
        unsigned changed=0;
        for(int y=3;y<height-3;++y)for(int x=3;x<width-3;++x){size_t i=(y*width+x)*4;
            if(result[i]!=pixels[i])++changed;
            assert(std::abs(int(result[i+3])-128)<=1);
            if(std::fabs(x-y*1.25-7)>8){for(int c=0;c<3;++c)assert(std::abs(int(result[i+c])-int(pixels[i+c]))<=1);++uniformTotal;}
        }
        assert(changed>8);changedTotal+=changed;assert(glGetError()==GL_NO_ERROR);
    }
    const auto original=wglGetCurrentContext();const auto dc=wglGetCurrentDC();const auto other=wglCreateContext(dc);assert(other&&wglMakeCurrent(dc,other));
    assert(!aa.drawSmaa(64,51));aa.shutdown(); // Foreign context cannot retire these objects.
    assert(wglMakeCurrent(dc,original));wglDeleteContext(other);aa.shutdown();assert(aa.initialize(nullptr));aa.shutdown();
    bind(0x8D40,0);remove(2,frame);removeRbo(1,&rbo);removeSampler(3,samplers);glDeleteTextures(4,tex);active(0x84C0);
    assert(glGetError()==GL_NO_ERROR);
    std::printf("PASS: SMAA diagonal changes=%u uniform samples=%u; two sizes, supported0/2/4/8 MSAA, hostile state, invalid bounds and context ownership.\n",changedTotal,uniformTotal);
}
