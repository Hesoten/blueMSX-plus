// Webxr integration for pico 4, quest 3 with a-frame. No 3d models avilable on a-frame for steam frame so failback to old oculus model. I have official glb model from steam frame but i don't know its license so i am not including it.
// Press VR with your laser to enter in VR mode
// Press both grip buttons to go out of vr o with laser press exit vr button
// Copyright (C) 2026 Antonio Jose Ramos Marquez aka bigboss @psxdev
// SPDX-License-Identifier: BSD-3-Clause
(function () {
  if (!('xr' in navigator)) return;
  let vrInitialized = false;
  let aframeLoading = false;

  // Prevent background throttling from pausing emulation while in an immersive WebXR session and respect auto save
  const origHidden = Object.getOwnPropertyDescriptor(Document.prototype, 'hidden') || Object.getOwnPropertyDescriptor(document, 'hidden');
  const origVis = Object.getOwnPropertyDescriptor(Document.prototype, 'visibilityState') || Object.getOwnPropertyDescriptor(document, 'visibilityState');
  Object.defineProperty(document, 'hidden', { configurable: true, get: () => window.msxInVrMode ? false : Boolean(origHidden?.get?.call(document)) });
  Object.defineProperty(document, 'visibilityState', { configurable: true, get: () => window.msxInVrMode ? 'visible' : (origVis?.get?.call(document) || 'visible') });

  function bootWebXR() {

    // Maps xr-standard WebXR controllers (PICO, Meta Quest, SteamVR) to MSX inputs
    AFRAME.registerComponent('webxr-msx-controls', {
      init: function () {
        this.pressed = {};
        this.deadzone = 0.42;
        // Release all active keys/buttons whenever the VR session ends
        this.el.sceneEl.addEventListener('exit-vr', () => this.releaseAll());
      },

      emitInput: function (id, active, selector, keyCode, keyName) {
        if (this.pressed[id] === active) return;
        this.pressed[id] = active;

        const btnEl = selector ? document.querySelector(selector) : null;
        if (btnEl) {
          btnEl.dispatchEvent(new PointerEvent(active ? 'pointerdown' : 'pointerup', {
            bubbles: true, cancelable: true, pointerId: 1, isPrimary: true
          }));
        }
        if (keyCode) {
          window.dispatchEvent(new KeyboardEvent(active ? 'keydown' : 'keyup', {
            code: keyCode, key: keyName, bubbles: true
          }));
        }
      },

      releaseAll: function () {
        const map = { up: [null, 'ArrowUp', 'ArrowUp'], down: [null, 'ArrowDown', 'ArrowDown'], left: [null, 'ArrowLeft', 'ArrowLeft'], right: [null, 'ArrowRight', 'ArrowRight'], a: ['#shots button[data-b="0"]', 'Space', ' '], b: ['#shots button[data-b="1"]', 'KeyM', 'm'], enter: [null, 'Enter', 'Enter'] };
        for (const k of Object.keys(this.pressed)) {
          if (this.pressed[k] && map[k]) this.emitInput(k, false, map[k][0], map[k][1], map[k][2]);
        }
      },


      tick: function () {
        const session = this.el.sceneEl.xrSession;
        if (!session) return;

        let up = false, down = false, left = false, right = false;
        let fireA = false, fireB = false, enter = false;
        let leftGrip = false, rightGrip = false;

        for (const src of session.inputSources) {
          if (!src.gamepad || !src.gamepad.buttons) continue;
          const { axes, buttons } = src.gamepad;

          // Thumbstick axes (axes 2 and 3 in xr-standard profile)
          if (axes && axes.length >= 4) {
            if (axes[2] < -this.deadzone) left = true;
            if (axes[2] >  this.deadzone) right = true;
            if (axes[3] < -this.deadzone) up = true;
            if (axes[3] >  this.deadzone) down = true;
          }

          // Right controller: Trigger (0) or Primary button A (4) -> Fire A / Space
          // Secondary button B (5) -> Fire B / M | Squeeze / Grip (1) -> Enter
          if (src.handedness === 'right') {
            if ((!window.msxVrPointerHover && buttons[0]?.pressed) || buttons[4]?.pressed) fireA = true;
            if (buttons[5]?.pressed) fireB = true;
            if (buttons[1]?.pressed) {
              enter = true;
              rightGrip = true;
            }
          }

          // Left controller: Trigger (0) -> Fire A | Squeeze / Grip (1) -> Enter
          if (src.handedness === 'left') {
            if (!window.msxVrPointerHover && buttons[0]?.pressed) fireA = true;
            if (buttons[1]?.pressed) {
              enter = true;
              leftGrip = true;
            }
          }
        }

        // Pressing both Grip buttons simultaneously releases inputs and exits VR
        if (leftGrip && rightGrip) {
          this.releaseAll();
          this.el.sceneEl.exitVR();
          return;
        }

        this.emitInput('up',    up,    null,                        'ArrowUp',    'ArrowUp');
        this.emitInput('down',  down,  null,                        'ArrowDown',  'ArrowDown');
        this.emitInput('left',  left,  null,                        'ArrowLeft',  'ArrowLeft');
        this.emitInput('right', right, null,                        'ArrowRight', 'ArrowRight');
        this.emitInput('a',     fireA, '#shots button[data-b="0"]', 'Space',      ' ');
        this.emitInput('b',     fireB, '#shots button[data-b="1"]', 'KeyM',       'm');
        this.emitInput('enter', enter, null,                        'Enter',      'Enter');
      }

    });

    // Animates triggers, grips, face buttons, and thumbsticks on PICO 4 & Quest GLB models
    AFRAME.registerComponent('webxr-controller-animator', {
      schema: {
        hand: { type: 'string', default: 'right' }
      },

      init: function () {
        this.parts = {};
        this.ready = false;
        this.isPico = false;

        this.el.addEventListener('model-loaded', () => {
          this.parts = {};
          this.el.object3D.traverse((node) => {
            if (node.name) {
              this.parts[node.name] = node;
            }
          });

          if (this.parts.RJoystick || this.parts.LJoystick || /Pico/i.test(navigator.userAgent || '')) {
            this.isPico = true;
          }
          this.ready = true;
        });
      },

      tick: function () {
        if (!this.ready) return;

        // Let A-Frame's native oculus-touch-controls handle Quest when active
        if (!this.isPico && this.el.components['oculus-touch-controls']?.controller) return;

        const session = this.el.sceneEl.xrSession || this.el.sceneEl.renderer?.xr?.getSession();
        if (!session) return;

        const hand = this.data.hand;

        for (const source of session.inputSources) {
          if (source.handedness !== hand || !source.gamepad || !source.gamepad.buttons) continue;
          const gp = source.gamepad;

          // Trigger (button 0)
          if (gp.buttons[0]) {
            this.moveValueNode(
              'xr_standard_trigger_pressed_value',
              'xr_standard_trigger_pressed_min',
              'xr_standard_trigger_pressed_max',
              gp.buttons[0].value
            );
          }

          // Grip / Squeeze (button 1)
          if (gp.buttons[1]) {
            this.moveValueNode(
              'xr_standard_squeeze_pressed_value',
              'xr_standard_squeeze_pressed_min',
              'xr_standard_squeeze_pressed_max',
              gp.buttons[1].value
            );
          }

          // Face buttons A/B (right) or X/Y (left)
          if (hand === 'right') {
            if (gp.buttons[4]) this.moveButton('a_button', gp.buttons[4].pressed);
            if (gp.buttons[5]) this.moveButton('b_button', gp.buttons[5].pressed);
          } else {
            if (gp.buttons[4]) this.moveButton('x_button', gp.buttons[4].pressed);
            if (gp.buttons[5]) this.moveButton('y_button', gp.buttons[5].pressed);
          }

          // Thumbstick axes & click
          const x = (gp.axes && gp.axes[2]) || 0;
          const y = (gp.axes && gp.axes[3]) || 0;
          const stickPressed = Boolean(gp.buttons[3] && gp.buttons[3].pressed);
          this.moveThumbstick(x, y, stickPressed, hand);
        }
      },

      moveValueNode: function (valueName, minName, maxName, amount) {
        const v = this.parts[valueName];
        const a = this.parts[minName];
        const b = this.parts[maxName];
        if (!v || !a || !b) return;

        v.position.lerpVectors(a.position, b.position, amount);
        v.quaternion.slerpQuaternions(a.quaternion, b.quaternion, amount);
      },

      moveButton: function (name, pressed) {
        this.moveValueNode(
          name + '_pressed_value',
          name + '_pressed_min',
          name + '_pressed_max',
          pressed ? 1 : 0
        );
      },

      moveThumbstick: function (x, y, pressed, hand) {
        this.moveValueNode(
          'xr_standard_thumbstick_pressed_value',
          'xr_standard_thumbstick_pressed_min',
          'xr_standard_thumbstick_pressed_max',
          pressed ? 1 : 0
        );

        if (this.isPico) {
          const stick = this.parts.xr_standard_thumbstick_yaxis_pressed_value;
          if (stick) {
            stick.rotation.x = y * 0.25;
            stick.rotation.y = -x * 0.25;
          }
          return;
        }

        const thumbX = this.parts.xr_standard_thumbstick_xaxis_pressed_value;
        const thumbY = this.parts.xr_standard_thumbstick_yaxis_pressed_value;
        if (thumbX && thumbY) {
          const fixedX = hand === 'left' ? -x : x;
          thumbX.rotation.z = -fixedX * 0.35;
          thumbY.rotation.x = y * 0.35;
        }
      }
    });
    // Syncs raw RGBA frames from takePicture() onto the 3D WebXR screen plane
    AFRAME.registerComponent('msx-screen-sync', {
      init: function () {
        this.rawCanvas = document.createElement('canvas');
        this.rawCtx = this.rawCanvas.getContext('2d', { alpha: false });
        this.texture = null;
        this.lastW = 0;
        this.lastH = 0;
        this.lastCount = -1;
      },

      tick: function () {
        if (!this.el.sceneEl.is('vr-mode')) return;

        const raw = window.msxLastRaw;
        const mesh = this.el.getObject3D('mesh');

        if (raw && raw.picture && raw.w > 0 && raw.h > 0 && mesh) {
          if (!this.texture || this.lastW !== raw.w || this.lastH !== raw.h) {
            if (this.texture) this.texture.dispose();
            this.lastW = raw.w;
            this.lastH = raw.h;
            this.rawCanvas.width = raw.w;
            this.rawCanvas.height = raw.h;

            this.texture = new THREE.CanvasTexture(this.rawCanvas);
            this.texture.minFilter = THREE.NearestFilter;
            this.texture.magFilter = THREE.NearestFilter;
            this.texture.generateMipmaps = false;
            if (THREE.SRGBColorSpace) this.texture.colorSpace = THREE.SRGBColorSpace;

            mesh.material = new THREE.MeshBasicMaterial({ map: this.texture, side: THREE.FrontSide });
            mesh.material.needsUpdate = true;
          }

          if (this.lastCount !== window.msxFrameCount) {
            this.lastCount = window.msxFrameCount;
            try {
              const bytes = new Uint8ClampedArray(raw.picture);
              if (bytes.length === raw.w * raw.h * 4) {
                this.rawCtx.putImageData(new ImageData(bytes, raw.w, raw.h), 0, 0);
                this.texture.needsUpdate = true;
              }
            } catch (e) {}
          }
        }

        if (window.msxDrawFrame) window.msxDrawFrame();
      }
    });

    const style = document.createElement('style');
    style.textContent = `
      #vr-scene-wrap { position: fixed; inset: 0; pointer-events: none; z-index: 9998; }
      #vr-scene-wrap a-scene:not(.a-fullscreen) canvas.a-canvas { display: none !important; }
      #vr-scene-wrap .a-enter-vr { pointer-events: auto !important; bottom: 16px; right: 16px; }
    `;
    document.head.appendChild(style);

    const wrap = document.createElement('div');
    wrap.id = 'vr-scene-wrap';

    const scene = document.createElement('a-scene');
    scene.setAttribute('embedded', '');
    scene.setAttribute('webxr-msx-controls', '');
    scene.setAttribute('webxr', 'optionalFeatures: local-floor;');
    scene.setAttribute('vr-mode-ui', 'enabled: true');

    const sky = document.createElement('a-sky');
    sky.setAttribute('color', '#121622');
    scene.appendChild(sky);

    const ambLight = document.createElement('a-light');
    ambLight.setAttribute('type', 'ambient');
    ambLight.setAttribute('color', '#ffffff');
    ambLight.setAttribute('intensity', '0.85');
    scene.appendChild(ambLight);

    const dirLight = document.createElement('a-light');
    dirLight.setAttribute('type', 'directional');
    dirLight.setAttribute('color', '#dbeafe');
    dirLight.setAttribute('intensity', '0.9');
    dirLight.setAttribute('position', '1 3 2');
    scene.appendChild(dirLight);

    const bezel = document.createElement('a-plane');
    bezel.setAttribute('position', '0 1.45 -2.12');
    bezel.setAttribute('width', '2.52');
    bezel.setAttribute('height', '1.92');
    bezel.setAttribute('color', '#2a3346');
    bezel.setAttribute('shader', 'flat');
    scene.appendChild(bezel);

    const screenPlane = document.createElement('a-plane');
    screenPlane.setAttribute('id', 'msx-vr-screen');
    screenPlane.setAttribute('position', '0 1.45 -2.10');
    screenPlane.setAttribute('width', '2.40');
    screenPlane.setAttribute('height', '1.80');
    screenPlane.setAttribute('color', '#ffffff');
    screenPlane.setAttribute('shader', 'flat');
    screenPlane.setAttribute('msx-screen-sync', '');
    scene.appendChild(screenPlane);

    // 3D "EXIT VR" button drawn on a 2D canvas (avoids external CDN font fetches)
    const makeExitTex = function (hover) {
      const c = document.createElement('canvas');
      c.width = 256;
      c.height = 80;
      const g = c.getContext('2d');
      g.fillStyle = hover ? '#334155' : '#1e293b';
      g.fillRect(0, 0, 256, 80);
      g.strokeStyle = hover ? '#f87171' : '#475569';
      g.lineWidth = 4;
      g.strokeRect(2, 2, 252, 76);
      g.fillStyle = '#f87171';
      g.font = 'bold 34px system-ui, -apple-system, sans-serif';
      g.textAlign = 'center';
      g.textBaseline = 'middle';
      g.fillText('EXIT VR', 128, 42);
      const tex = new THREE.CanvasTexture(c);
      if (THREE.SRGBColorSpace) tex.colorSpace = THREE.SRGBColorSpace;
      return tex;
    };

    const texIdle = makeExitTex(false);
    const texHover = makeExitTex(true);

    const exitBtn = document.createElement('a-plane');
    exitBtn.setAttribute('id', 'vr-exit-btn');
    exitBtn.setAttribute('class', 'vr-clickable');
    exitBtn.setAttribute('position', '0 0.36 -2.05');
    exitBtn.setAttribute('rotation', '-15 0 0');
    exitBtn.setAttribute('width', '0.52');
    exitBtn.setAttribute('height', '0.16');

    exitBtn.addEventListener('loaded', function () {
      const m = exitBtn.getObject3D('mesh');
      if (m) m.material = new THREE.MeshBasicMaterial({ map: texIdle });
    });
    exitBtn.addEventListener('mouseenter', function () {
      window.msxVrPointerHover = true;
      const m = exitBtn.getObject3D('mesh');
      if (m) { m.material.map = texHover; m.material.needsUpdate = true; }
    });
    exitBtn.addEventListener('mouseleave', function () {
      window.msxVrPointerHover = false;
      const m = exitBtn.getObject3D('mesh');
      if (m) { m.material.map = texIdle; m.material.needsUpdate = true; }
    });

    exitBtn.addEventListener('click', function () {
      if (scene.is('vr-mode')) scene.exitVR();
    });
    scene.appendChild(exitBtn);


    const cam = document.createElement('a-camera');
    cam.setAttribute('position', '0 1.45 0');
    scene.appendChild(cam);

   
    // Load local 3D controller models directly (avoids any external CDN requests under strict CSP)
    ['left', 'right'].forEach(function (hand) {
      const ctrl = document.createElement('a-entity');
      ctrl.setAttribute('laser-controls', 'hand: ' + hand + '; model: false');
      ctrl.setAttribute(
        'raycaster',
        'objects: .vr-clickable; showLine: true; far: 3.5; lineColor: #38bdf8; lineOpacity: 0.45'
      );
      ctrl.setAttribute('webxr-controller-animator', 'hand: ' + hand);

      const modelEl = document.createElement('a-entity');
      modelEl.setAttribute('rotation', '-40 0 0');
      modelEl.setAttribute('position', '0 -0.02 0.04');
      ctrl.appendChild(modelEl);

      ctrl.addEventListener('controllerconnected', function (evt) {
        const profiles = (evt.detail?.component?.controller?.profiles || []).join(',').toLowerCase();
        const ua = (navigator.userAgent || '').toLowerCase();
        let folder = 'meta-quest-touch-plus';

        if (profiles.includes('pico-4u')) folder = 'pico-4u';
        else if (profiles.includes('pico') || ua.includes('pico')) folder = 'pico-4';
        else if (profiles.includes('touch-pro')) folder = 'meta-quest-touch-pro';
        else if (profiles.includes('touch-plus-v2')) folder = 'meta-quest-touch-plus-v2';

        modelEl.setAttribute('gltf-model', 'url(vr/controllers/webxr-input-profiles/' + folder + '/' + hand + '.glb)');

        // Override laser-controls default ray angle and origin after controllerconnected
        setTimeout(function () {
          //ctrl.setAttribute('raycaster', 'origin: 0 -0.042 0.005; direction: 0 -0.643 -0.766');}, 0);
          
          const isPico = folder.startsWith('pico');
          if (isPico) {
            const xOffset = hand === 'left' ? -0.012 : 0.012;
            ctrl.setAttribute('raycaster', `origin: ${xOffset} -0.052 -0.005; direction: 0 -0.574 -0.819`);
          } else {
            // Quest 3 / Steam Frame calibration
            ctrl.setAttribute('raycaster', 'origin: 0 -0.068  -0.015; direction: 0 -0.85 -0.53');          }
        }, 0);
      });

      scene.appendChild(ctrl);
    });


    wrap.appendChild(scene);
    document.body.appendChild(wrap);

    scene.addEventListener('loaded', function () {
      if (!scene.is('vr-mode')) scene.pause();
    });

    scene.addEventListener('enter-vr', function () {
      window.msxInVrMode = true;
      scene.play();
      const aCanvas = scene.querySelector('canvas.a-canvas');
      if (aCanvas) aCanvas.style.display = 'block';
    });

    scene.addEventListener('exit-vr', function () {
      window.msxInVrMode = false;
      window.msxVrPointerHover = false;
      const aCanvas = scene.querySelector('canvas.a-canvas');
      if (aCanvas) aCanvas.style.display = 'none';
      scene.pause();
      if (window.msxScheduleDraw) window.msxScheduleDraw();
    });
  } // <-- end function bootWebXR()
  window.setWebXREnabled = function (enabled) {
    const existingWrap = document.getElementById('vr-scene-wrap');
    if (!enabled) {
      if (existingWrap) {
        const scene = existingWrap.querySelector('a-scene');
        if (scene && scene.is('vr-mode')) scene.exitVR();
        existingWrap.hidden = true;
      }
      return;
    }

    if (vrInitialized) {
      if (existingWrap) existingWrap.hidden = false;
      return;
    }

    const start = function () {
      if (vrInitialized) return;
      vrInitialized = true;
      bootWebXR();
    };

    if (typeof AFRAME !== 'undefined') {
      start();
      return;
    }

    if (aframeLoading) return;
    aframeLoading = true;
    const script = document.createElement('script');
    script.src = 'vr/aframe.min.js';
    script.onload = function () {
      aframeLoading = false;
      start();
    };
    script.onerror = function () {
      aframeLoading = false;
    };
    document.head.appendChild(script);
  };
})();

