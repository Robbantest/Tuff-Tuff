// Thin WebGL2 + Web Audio bridge for our C++20 WebAssembly custom renderer.
// Provides zero-copy TypedArray views directly into WASM linear memory.

export async function createWasmEngine(canvas, wasmUrl = "./game.wasm") {
  const gl = canvas.getContext("webgl2", {
    antialias: true,
    alpha: false,
    depth: true,
    powerPreference: "high-performance",
  });
  if (!gl) {
    throw new Error("WebGL2 stöds inte i din webbläsare.");
  }

  let wasmMemory = null;
  let cachedBuf = null;
  let u8View = null;
  let u32View = null;
  let f32View = null;
  const decoder = new TextDecoder("utf-8");
  function syncViews() {
    const buf = wasmMemory.buffer;
    if (buf !== cachedBuf) {
      cachedBuf = buf;
      u8View = new Uint8Array(buf);
      u32View = new Uint32Array(buf);
      f32View = new Float32Array(buf);
    }
  }
  const getU8 = () => { syncViews(); return u8View; };
  const getU32 = () => { syncViews(); return u32View; };
  const getF32 = () => { syncViews(); return f32View; };
  const readStr = (ptr, len) => decoder.decode(getU8().subarray(ptr, ptr + len));

  // WebGL state caches to skip redundant driver calls
  let curProg = -1;
  let curVao = -1;
  const curTex = [-1, -1, -1, -1, -1, -1, -1, -1];
  let curDepthTest = -1;
  let curDepthWrite = -1;
  let curBlendMode = -1;
  let curCullMode = -1;
  let curPolyOffset = -1;

  // Handle tables (0 = invalid)
  const programs = [null];
  const uniforms = [null];
  const meshes = [null]; // { vao, vbo, ibo, count, vCap, iCap }
  const textures = [null];
  const shadowFbos = [null]; // { fbo, tex, size }
  const rsmFbos = [null];    // { fbo, fluxTex, normTex, depthRb, size }

  // Web Audio procedural sound effects (unlocked on first user click)
  let audioCtx = null;
  let muted = false;
  function ensureAudio() {
    if (!audioCtx) {
      const AC = window.AudioContext || window.webkitAudioContext;
      if (AC) audioCtx = new AC();
    }
    if (audioCtx && audioCtx.state === "suspended") {
      audioCtx.resume().catch(() => {});
    }
  }
  function tone(freq, freqEnd, dur, type, vol, delay = 0) {
    if (muted || !audioCtx) return;
    const t0 = audioCtx.currentTime + delay;
    const osc = audioCtx.createOscillator();
    const g = audioCtx.createGain();
    osc.type = type;
    osc.frequency.setValueAtTime(freq, t0);
    if (freqEnd !== freq) osc.frequency.exponentialRampToValueAtTime(Math.max(20, freqEnd), t0 + dur);
    g.gain.setValueAtTime(0.0001, t0);
    g.gain.linearRampToValueAtTime(vol, t0 + 0.012);
    g.gain.exponentialRampToValueAtTime(0.0001, t0 + dur);
    osc.connect(g);
    g.connect(audioCtx.destination);
    osc.start(t0);
    osc.stop(t0 + dur + 0.02);
  }

  function playSfx(id, vol = 0.5, pitch = 1.0) {
    if (muted) return;
    ensureAudio();
    if (!audioCtx) return;
    const v = Math.min(0.35, vol * 0.28);
    switch (id) {
      case 0: // SNAP (crisp wooden/magnet click)
        tone(520 * pitch, 240 * pitch, 0.06, "triangle", v);
        tone(1100 * pitch, 650 * pitch, 0.03, "sine", v * 0.4, 0.015);
        break;
      case 1: // PLACE_WOOD
        tone(340 * pitch, 180 * pitch, 0.08, "triangle", v * 0.9);
        break;
      case 2: // PLACE_METAL
        tone(780 * pitch, 420 * pitch, 0.07, "square", v * 0.25);
        break;
      case 3: // DELETE
        tone(280 * pitch, 110 * pitch, 0.11, "sawtooth", v * 0.35);
        break;
      case 4: // SWITCH_CLICK
        tone(420 * pitch, 260 * pitch, 0.055, "square", v * 0.28);
        tone(620 * pitch, 460 * pitch, 0.045, "triangle", v * 0.45, 0.025);
        break;
      case 5: // SWITCH_LOCK
        tone(190 * pitch, 140 * pitch, 0.08, "square", v * 0.22);
        break;
      case 6: // HORN_STEAM (classic twin-tone whistle)
        tone(523, 515, 0.55, "triangle", v * 0.85);
        tone(659, 648, 0.55, "sine", v * 0.65);
        break;
      case 7: // HORN_ELECTRIC (Swedish SJ Rc4 two-tone horn)
        tone(392, 392, 0.48, "sawtooth", v * 0.35);
        tone(494, 494, 0.48, "triangle", v * 0.55);
        break;
      case 8: // HORN_BRIO (cheerful wooden toy choo-choo)
        tone(587, 580, 0.22, "sine", v * 0.9);
        tone(784, 770, 0.28, "sine", v * 0.8, 0.20);
        break;
      case 9: // SELECT_LOCO
        tone(440, 660, 0.18, "triangle", v * 0.65);
        tone(660, 880, 0.22, "sine", v * 0.45, 0.09);
        break;
      case 11: // UI_CLICK
        tone(680 * pitch, 520 * pitch, 0.04, "sine", v * 0.35);
        break;
    }
  }

  function compileShader(type, src) {
    const sh = gl.createShader(type);
    gl.shaderSource(sh, src);
    gl.compileShader(sh);
    if (!gl.getShaderParameter(sh, gl.COMPILE_STATUS)) {
      const log = gl.getShaderInfoLog(sh);
      console.error("Shader compile error:", log, src);
      throw new Error("Shader compile error: " + log);
    }
    return sh;
  }

  const imports = {
    env: {
      gl_create_program(vsPtr, vsLen, fsPtr, fsLen) {
        const vs = compileShader(gl.VERTEX_SHADER, readStr(vsPtr, vsLen));
        const fs = compileShader(gl.FRAGMENT_SHADER, readStr(fsPtr, fsLen));
        const p = gl.createProgram();
        gl.attachShader(p, vs);
        gl.attachShader(p, fs);
        gl.linkProgram(p);
        if (!gl.getProgramParameter(p, gl.LINK_STATUS)) {
          const log = gl.getProgramInfoLog(p);
          console.error("Program link error:", log);
          throw new Error("Program link error: " + log);
        }
        gl.deleteShader(vs);
        gl.deleteShader(fs);
        programs.push(p);
        return programs.length - 1;
      },
      gl_use_program(prog) {
        if (prog === curProg) return;
        curProg = prog;
        gl.useProgram(programs[prog] || null);
      },
      gl_get_uniform(prog, namePtr, nameLen) {
        const loc = gl.getUniformLocation(programs[prog], readStr(namePtr, nameLen));
        uniforms.push(loc);
        return uniforms.length - 1;
      },
      gl_uniform1i(loc, v) { if (uniforms[loc]) gl.uniform1i(uniforms[loc], v); },
      gl_uniform1f(loc, v) { if (uniforms[loc]) gl.uniform1f(uniforms[loc], v); },
      gl_uniform2f(loc, x, y) { if (uniforms[loc]) gl.uniform2f(uniforms[loc], x, y); },
      gl_uniform3f(loc, x, y, z) { if (uniforms[loc]) gl.uniform3f(uniforms[loc], x, y, z); },
      gl_uniform4f(loc, x, y, z, w) { if (uniforms[loc]) gl.uniform4f(uniforms[loc], x, y, z, w); },
      gl_uniform_mat4(loc, ptr) {
        if (!uniforms[loc]) return;
        const off = ptr >> 2;
        gl.uniformMatrix4fv(uniforms[loc], false, getF32().subarray(off, off + 16));
      },
      gl_uniform_3fv(loc, ptr, count) {
        if (!uniforms[loc]) return;
        const off = ptr >> 2;
        gl.uniform3fv(uniforms[loc], getF32().subarray(off, off + count * 3));
      },
      gl_uniform_4fv(loc, ptr, count) {
        if (!uniforms[loc]) return;
        const off = ptr >> 2;
        gl.uniform4fv(uniforms[loc], getF32().subarray(off, off + count * 4));
      },
      gl_create_mesh(vPtr, vFloats, iPtr, iCount) {
        const vao = gl.createVertexArray();
        const vbo = gl.createBuffer();
        const ibo = gl.createBuffer();
        gl.bindVertexArray(vao);

        gl.bindBuffer(gl.ARRAY_BUFFER, vbo);
        const vOff = vPtr >> 2;
        gl.bufferData(gl.ARRAY_BUFFER, getF32().subarray(vOff, vOff + vFloats), gl.STATIC_DRAW);

        gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, ibo);
        const iOff = iPtr >> 2;
        gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, getU32().subarray(iOff, iOff + iCount), gl.STATIC_DRAW);

        const stride = 14 * 4;
        gl.enableVertexAttribArray(0);
        gl.vertexAttribPointer(0, 3, gl.FLOAT, false, stride, 0);
        gl.enableVertexAttribArray(1);
        gl.vertexAttribPointer(1, 3, gl.FLOAT, false, stride, 3 * 4);
        gl.enableVertexAttribArray(2);
        gl.vertexAttribPointer(2, 2, gl.FLOAT, false, stride, 6 * 4);
        gl.enableVertexAttribArray(3);
        gl.vertexAttribPointer(3, 4, gl.FLOAT, false, stride, 8 * 4);
        gl.enableVertexAttribArray(4);
        gl.vertexAttribPointer(4, 2, gl.FLOAT, false, stride, 12 * 4);

        gl.bindVertexArray(null);
        curVao = -1;
        meshes.push({ vao, vbo, ibo, count: iCount, vCap: vFloats, iCap: iCount });
        return meshes.length - 1;
      },
      gl_update_mesh(meshId, vPtr, vFloats, iPtr, iCount) {
        const m = meshes[meshId];
        if (!m) return;
        gl.bindVertexArray(m.vao);
        gl.bindBuffer(gl.ARRAY_BUFFER, m.vbo);
        const vOff = vPtr >> 2;
        const vData = getF32().subarray(vOff, vOff + vFloats);
        if (vFloats <= m.vCap) {
          gl.bufferSubData(gl.ARRAY_BUFFER, 0, vData);
        } else {
          gl.bufferData(gl.ARRAY_BUFFER, vData, gl.DYNAMIC_DRAW);
          m.vCap = vFloats;
        }
        gl.bindBuffer(gl.ELEMENT_ARRAY_BUFFER, m.ibo);
        const iOff = iPtr >> 2;
        const iData = getU32().subarray(iOff, iOff + iCount);
        if (iCount <= m.iCap) {
          gl.bufferSubData(gl.ELEMENT_ARRAY_BUFFER, 0, iData);
        } else {
          gl.bufferData(gl.ELEMENT_ARRAY_BUFFER, iData, gl.DYNAMIC_DRAW);
          m.iCap = iCount;
        }
        m.count = iCount;
        gl.bindVertexArray(null);
        curVao = -1;
      },
      gl_destroy_mesh(meshId) {
        const m = meshes[meshId];
        if (!m) return;
        if (curVao === meshId) curVao = -1;
        gl.deleteVertexArray(m.vao);
        gl.deleteBuffer(m.vbo);
        gl.deleteBuffer(m.ibo);
        meshes[meshId] = null;
      },
      gl_draw_mesh(meshId) {
        const m = meshes[meshId];
        if (!m || m.count === 0) return;
        if (curVao !== meshId) {
          gl.bindVertexArray(m.vao);
          curVao = meshId;
        }
        gl.drawElements(gl.TRIANGLES, m.count, gl.UNSIGNED_INT, 0);
      },
      gl_create_texture(w, h, rgbaPtr, repeat, mipmap) {
        const t = gl.createTexture();
        gl.bindTexture(gl.TEXTURE_2D, t);
        const bytes = getU8().subarray(rgbaPtr, rgbaPtr + w * h * 4);
        gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, w, h, 0, gl.RGBA, gl.UNSIGNED_BYTE, bytes);
        const wrap = repeat ? gl.REPEAT : gl.CLAMP_TO_EDGE;
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, wrap);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, wrap);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
        if (mipmap) {
          gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR);
          gl.generateMipmap(gl.TEXTURE_2D);
        } else {
          gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR);
        }
        curTex[0] = -1;
        textures.push(t);
        return textures.length - 1;
      },
      gl_bind_texture(slot, texId) {
        if (curTex[slot] === texId) return;
        curTex[slot] = texId;
        gl.activeTexture(gl.TEXTURE0 + slot);
        gl.bindTexture(gl.TEXTURE_2D, textures[texId] || null);
      },
      gl_create_shadow_fbo(size) {
        const tex = gl.createTexture();
        gl.bindTexture(gl.TEXTURE_2D, tex);
        gl.texImage2D(gl.TEXTURE_2D, 0, gl.DEPTH_COMPONENT24, size, size, 0, gl.DEPTH_COMPONENT, gl.UNSIGNED_INT, null);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE);
        gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);

        const fbo = gl.createFramebuffer();
        gl.bindFramebuffer(gl.FRAMEBUFFER, fbo);
        gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.TEXTURE_2D, tex, 0);
        gl.drawBuffers([gl.NONE]);
        gl.readBuffer(gl.NONE);
        const status = gl.checkFramebufferStatus(gl.FRAMEBUFFER);
        if (status !== gl.FRAMEBUFFER_COMPLETE) {
          console.warn("Shadow FBO incomplete, status:", status);
        }
        gl.bindFramebuffer(gl.FRAMEBUFFER, null);
        shadowFbos.push({ fbo, tex, size });
        return shadowFbos.length - 1;
      },
      gl_bind_shadow_fbo(id, size) {
        const s = shadowFbos[id];
        gl.bindFramebuffer(gl.FRAMEBUFFER, s ? s.fbo : null);
        gl.viewport(0, 0, size, size);
      },
      gl_bind_shadow_tex(slot, id) {
        const s = shadowFbos[id];
        curTex[slot] = -1;
        gl.activeTexture(gl.TEXTURE0 + slot);
        gl.bindTexture(gl.TEXTURE_2D, s ? s.tex : null);
      },
      gl_create_rsm_fbo(size) {
        function makeColorTarget() {
          const t = gl.createTexture();
          gl.bindTexture(gl.TEXTURE_2D, t);
          gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA8, size, size, 0, gl.RGBA, gl.UNSIGNED_BYTE, null);
          gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR);
          gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.LINEAR);
          gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE);
          gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
          gl.generateMipmap(gl.TEXTURE_2D);
          return t;
        }
        const fluxTex = makeColorTarget();
        const normTex = makeColorTarget();
        const depthRb = gl.createRenderbuffer();
        gl.bindRenderbuffer(gl.RENDERBUFFER, depthRb);
        gl.renderbufferStorage(gl.RENDERBUFFER, gl.DEPTH_COMPONENT24, size, size);

        const fbo = gl.createFramebuffer();
        gl.bindFramebuffer(gl.FRAMEBUFFER, fbo);
        gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT0, gl.TEXTURE_2D, fluxTex, 0);
        gl.framebufferTexture2D(gl.FRAMEBUFFER, gl.COLOR_ATTACHMENT1, gl.TEXTURE_2D, normTex, 0);
        gl.framebufferRenderbuffer(gl.FRAMEBUFFER, gl.DEPTH_ATTACHMENT, gl.RENDERBUFFER, depthRb);
        gl.drawBuffers([gl.COLOR_ATTACHMENT0, gl.COLOR_ATTACHMENT1]);
        const status = gl.checkFramebufferStatus(gl.FRAMEBUFFER);
        if (status !== gl.FRAMEBUFFER_COMPLETE) {
          console.warn("RSM FBO incomplete, status:", status);
        }
        gl.bindFramebuffer(gl.FRAMEBUFFER, null);
        gl.bindRenderbuffer(gl.RENDERBUFFER, null);
        curTex[0] = -1;
        rsmFbos.push({ fbo, fluxTex, normTex, depthRb, size });
        return rsmFbos.length - 1;
      },
      gl_bind_rsm_fbo(id, size) {
        const r = rsmFbos[id];
        gl.bindFramebuffer(gl.FRAMEBUFFER, r ? r.fbo : null);
        gl.viewport(0, 0, size, size);
        gl.drawBuffers([gl.COLOR_ATTACHMENT0, gl.COLOR_ATTACHMENT1]);
      },
      gl_finish_rsm_and_bind_tex(id, fluxSlot, normSlot) {
        const r = rsmFbos[id];
        gl.bindFramebuffer(gl.FRAMEBUFFER, null);
        curTex[fluxSlot] = -1;
        gl.activeTexture(gl.TEXTURE0 + fluxSlot);
        gl.bindTexture(gl.TEXTURE_2D, r ? r.fluxTex : null);
        if (r) gl.generateMipmap(gl.TEXTURE_2D);
        curTex[normSlot] = -1;
        gl.activeTexture(gl.TEXTURE0 + normSlot);
        gl.bindTexture(gl.TEXTURE_2D, r ? r.normTex : null);
        if (r) gl.generateMipmap(gl.TEXTURE_2D);
      },
      gl_bind_default_fb(w, h) {
        gl.bindFramebuffer(gl.FRAMEBUFFER, null);
        gl.viewport(0, 0, w, h);
      },
      gl_clear(r, g, b, a, depthOnly) {
        if (depthOnly) {
          gl.clear(gl.DEPTH_BUFFER_BIT);
        } else {
          gl.clearColor(r, g, b, a);
          gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
        }
      },
      gl_set_state(depthTest, depthWrite, blendMode, cullMode, polyOffset) {
        if (depthTest !== curDepthTest) {
          curDepthTest = depthTest;
          if (depthTest) gl.enable(gl.DEPTH_TEST); else gl.disable(gl.DEPTH_TEST);
        }
        if (depthWrite !== curDepthWrite) {
          curDepthWrite = depthWrite;
          gl.depthMask(!!depthWrite);
        }
        if (blendMode !== curBlendMode) {
          curBlendMode = blendMode;
          if (blendMode === 1) {
            gl.enable(gl.BLEND);
            gl.blendFunc(gl.SRC_ALPHA, gl.ONE_MINUS_SRC_ALPHA);
          } else {
            gl.disable(gl.BLEND);
          }
        }
        if (cullMode !== curCullMode) {
          curCullMode = cullMode;
          if (cullMode === 1) {
            gl.enable(gl.CULL_FACE);
            gl.cullFace(gl.BACK);
          } else {
            gl.disable(gl.CULL_FACE);
          }
        }
        if (polyOffset !== curPolyOffset) {
          curPolyOffset = polyOffset;
          if (polyOffset) {
            gl.enable(gl.POLYGON_OFFSET_FILL);
            gl.polygonOffset(2.0, 4.0);
          } else {
            gl.disable(gl.POLYGON_OFFSET_FILL);
          }
        }
      },
      js_play_sfx: playSfx,
    },
  };

  const forceJs = new URLSearchParams(location.search).has("jsfallback");
  let instance = null;
  if (!forceJs && typeof WebAssembly !== "undefined") {
    try {
      if (WebAssembly.instantiateStreaming) {
        try {
          const resp = fetch(wasmUrl);
          ({ instance } = await WebAssembly.instantiateStreaming(resp, imports));
        } catch (streamErr) {
          const buf = await (await fetch(wasmUrl)).arrayBuffer();
          ({ instance } = await WebAssembly.instantiate(buf, imports));
        }
      } else {
        const buf = await (await fetch(wasmUrl)).arrayBuffer();
        ({ instance } = await WebAssembly.instantiate(buf, imports));
      }
    } catch (wasmErr) {
      console.info("WebAssembly blockerades (t.ex. av CSP) — växlar till AOT-kompilerad JS-version:", wasmErr?.message || wasmErr);
    }
  }
  if (!instance) {
    const { instantiateWasmJs } = await import("./game.wasm.js?v=tuff4");
    instance = instantiateWasmJs(imports);
  }

  wasmMemory = instance.exports.memory;
  return {
    exports: instance.exports,
    readString(ptr, len) { return readStr(ptr, len); },
    setMuted(m) { muted = m; },
    isMuted() { return muted; },
    unlockAudio: ensureAudio,
  };
}
