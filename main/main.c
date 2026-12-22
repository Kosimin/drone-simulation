#include <stdio.h>
#include <string.h>
#include <stdint.h> 
#include "esp_timer.h"
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_mac.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "lwip/err.h"
#include "lwip/sys.h"
#include <esp_http_server.h>
#include "driver/i2c_master.h"

#define username "green lantern"
#define wifi_password "9876543210"

#define SDA GPIO_NUM_21
#define SCL GPIO_NUM_22

#define MPU_address 0x68

static volatile int ws_client_fd = -1;
static httpd_handle_t ws_server = NULL;
 


static const char *html_page =
    "<!DOCTYPE html>\n"
    "<html lang=\"en\">\n"
    "<head>\n"
    "<meta charset=\"UTF-8\">\n"
    "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1, viewport-fit=cover\">\n"
    "<title>Drone Flight Monitor</title>\n"
    "<style>\n"
    ":root {\n"
    "  --bg:#f3f6fb; --surface:#ffffff; --surface-2:#f8fafc; --border:#dce4ef;\n"
    "  --text:#172033; --muted:#68758a; --blue:#2563eb; --blue-soft:#eaf1ff;\n"
    "  --green:#15803d; --red:#dc2626; --orange:#ea580c; --shadow:0 8px 24px rgba(25,45,80,.07);\n"
    "}\n"
    "*{box-sizing:border-box}\n"
    "html,body{height:100%;margin:0;background:var(--bg);color:var(--text);font-family:Inter,ui-sans-serif,system-ui,-apple-system,\"Segoe UI\",sans-serif}\n"
    "body{overflow:hidden}\n"
    ".app{height:100%;display:flex;flex-direction:column}\n"
    "header{display:flex;align-items:center;justify-content:space-between;gap:16px;padding:15px 22px;background:#fff;border-bottom:1px solid var(--border);box-shadow:0 2px 10px rgba(25,45,80,.035);z-index:2}\n"
    ".brand{display:flex;align-items:center;gap:12px;min-width:220px}\n"
    ".brand-icon{width:38px;height:38px;border-radius:12px;background:var(--blue-soft);display:grid;place-items:center;color:var(--blue);font-size:20px}\n"
    "h1{font-size:17px;line-height:1.2;margin:0;font-weight:750;letter-spacing:-.025em}\n"
    ".subtitle{font-size:12px;color:var(--muted);margin-top:4px}\n"
    ".conn-row{display:flex;align-items:center;gap:9px;flex-wrap:wrap;justify-content:flex-end}\n"
    ".conn-row input{width:155px;min-width:110px;background:#fff;border:1px solid var(--border);border-radius:9px;color:var(--text);font:13px ui-monospace,SFMono-Regular,Consolas,monospace;padding:10px 11px;outline:none}\n"
    ".conn-row input:focus{border-color:var(--blue);box-shadow:0 0 0 3px #2563eb18}\n"
    "button{border:1px solid var(--border);background:#fff;color:var(--text);border-radius:9px;padding:9px 13px;font-size:13px;font-weight:650;cursor:pointer;transition:.15s}\n"
    "button:hover{border-color:#9bb8f7;background:#f8faff}\n"
    "button.primary{background:var(--blue);border-color:var(--blue);color:#fff}\n"
    "button.primary:hover{background:#1d4ed8}\n"
    ".status{display:flex;align-items:center;gap:7px;color:var(--muted);font-size:12px;white-space:nowrap}\n"
    ".status-dot{width:8px;height:8px;border-radius:50%;background:var(--red);flex-shrink:0}\n"
    ".status-dot.connected{background:#16a34a;box-shadow:0 0 0 3px #16a34a1c}\n"
    ".status-dot.connecting{background:#f59e0b}\n"
    "main{flex:1;display:flex;min-height:0;min-width:0;padding:16px;gap:16px}\n"
    ".viewport-wrap{flex:1;min-width:0;min-height:0;position:relative;background:linear-gradient(145deg,#fff,#f7faff);border:1px solid var(--border);border-radius:16px;overflow:hidden;box-shadow:var(--shadow)}\n"
    ".viewport{position:absolute;inset:0}\n"
    ".viewport canvas{display:block;width:100%;height:100%}\n"
    ".scene-label{position:absolute;top:15px;left:16px;pointer-events:none}\n"
    ".scene-label strong{display:block;font-size:13px}\n"
    ".scene-label span{display:block;font-size:11px;color:var(--muted);margin-top:4px}\n"
    ".hint{position:absolute;bottom:13px;left:50%;transform:translateX(-50%);font-size:11px;color:#64748b;background:#ffffffd9;border:1px solid #e2e8f0;padding:7px 11px;border-radius:8px;white-space:nowrap;pointer-events:none}\n"
    ".sidebar{width:310px;flex-shrink:0;overflow:auto;display:flex;flex-direction:column;gap:12px;padding-right:2px}\n"
    ".panel{background:var(--surface);border:1px solid var(--border);border-radius:13px;padding:14px 15px;box-shadow:var(--shadow)}\n"
    ".panel-title{font-size:11px;text-transform:uppercase;letter-spacing:.075em;color:var(--muted);margin:0 0 11px;font-weight:800}\n"
    ".row{display:flex;justify-content:space-between;align-items:center;gap:10px;padding:5px 0}\n"
    ".row+.row{border-top:1px solid #f0f3f8}\n"
    ".label{font-size:12px;color:var(--muted)}\n"
    ".value{font:600 13px ui-monospace,SFMono-Regular,Consolas,monospace;color:#26364d}\n"
    ".value.raw{color:#2563eb}.value.filtered{color:#15803d}\n"
    ".demo-toggle{display:flex;justify-content:space-between;align-items:center;gap:10px}\n"
    ".demo-toggle label{font-size:13px;font-weight:650;display:flex;align-items:center;gap:8px;cursor:pointer}\n"
    "input[type=checkbox]{accent-color:var(--blue)}\n"
    ".slider-group{display:none;margin-top:15px;padding-top:13px;border-top:1px solid var(--border)}\n"
    ".slider-group.active{display:block}\n"
    ".slider-row{margin-bottom:13px}\n"
    ".slider-row:last-child{margin-bottom:0}\n"
    ".slider-row label{display:flex;justify-content:space-between;font-size:12px;color:var(--muted);margin-bottom:7px}\n"
    ".slider-row label span:last-child{font-weight:700;color:var(--text)}\n"
    "input[type=range]{width:100%;accent-color:var(--blue)}\n"
    ".controls{display:grid;grid-template-columns:1fr 1fr;gap:8px}\n"
    ".key{display:flex;align-items:center;gap:8px;font-size:12px;color:var(--muted)}\n"
    "kbd{min-width:25px;text-align:center;padding:4px 6px;border:1px solid var(--border);border-bottom-width:2px;border-radius:6px;background:var(--surface-2);font:700 11px ui-monospace,monospace;color:#344256}\n"
    ".note{font-size:11px;line-height:1.5;color:var(--muted);margin:10px 0 0}\n"
    "@media(max-width:850px){body{overflow:auto}.app{min-height:100%;height:auto}header{align-items:flex-start;flex-direction:column}.conn-row{justify-content:flex-start;width:100%}main{flex-direction:column}.viewport-wrap{height:52vh;min-height:330px}.sidebar{width:100%;overflow:visible;display:grid;grid-template-columns:repeat(2,minmax(0,1fr))}.hint{font-size:10px;max-width:95%;white-space:normal;text-align:center}}\n"
    "@media(max-width:520px){main{padding:10px;gap:10px}.sidebar{grid-template-columns:1fr}.brand{min-width:0}.conn-row input{flex:1}.hint{bottom:8px}}\n"
    "</style>\n"
    "</head>\n"
    "<body>\n"
    "<div class=\"app\">\n"
    "<header>\n"
    "  <div class=\"brand\">\n"
    "    <div class=\"brand-icon\">✦</div>\n"
    "    <div><h1>Drone Flight Monitor</h1><div class=\"subtitle\">MPU6050 telemetry · 3D attitude simulator</div></div>\n"
    "  </div>\n"
    "  <div class=\"conn-row\">\n"
    "    <div class=\"status\"><span class=\"status-dot\" id=\"statusDot\"></span><span id=\"statusText\">Not connected</span></div>\n"
    "    <input type=\"text\" id=\"ipInput\" placeholder=\"ESP32 IP address\" aria-label=\"ESP32 IP address\">\n"
    "    <button class=\"primary\" id=\"connectBtn\">Connect</button>\n"
    "  </div>\n"
    "</header>\n"
    "<main>\n"
    "  <section class=\"viewport-wrap\">\n"
    "    <div class=\"viewport\" id=\"viewport\"></div>\n"
    "    <div class=\"scene-label\"><strong>Live 3D View</strong><span>Quadcopter · attitude and heading</span></div>\n"
    "    <div class=\"hint\">Drag to orbit · Scroll to zoom · W/S forward/back · A/D left/right · R reset</div>\n"
    "  </section>\n"
    "  <aside class=\"sidebar\">\n"
    "    <section class=\"panel\">\n"
    "      <div class=\"demo-toggle\"><p class=\"panel-title\" style=\"margin:0\">Simulation</p><label><input type=\"checkbox\" id=\"demoToggle\"> Demo mode</label></div>\n"
    "      <div class=\"slider-group\" id=\"sliderGroup\">\n"
    "        <div class=\"slider-row\"><label><span>Roll</span><span id=\"rollSliderVal\">0°</span></label><input type=\"range\" id=\"rollSlider\" min=\"-60\" max=\"60\" value=\"0\" step=\"1\"></div>\n"
    "        <div class=\"slider-row\"><label><span>Pitch</span><span id=\"pitchSliderVal\">0°</span></label><input type=\"range\" id=\"pitchSlider\" min=\"-60\" max=\"60\" value=\"0\" step=\"1\"></div>\n"
    "        <div class=\"slider-row\"><label><span>Sensor noise</span><span id=\"jitterSliderVal\">0.06</span></label><input type=\"range\" id=\"jitterSlider\" min=\"0\" max=\"20\" value=\"6\" step=\"1\"></div>\n"
    "      </div>\n"
    "    </section>\n"
    "    <section class=\"panel\"><p class=\"panel-title\">Raw accelerometer (g)</p>\n"
    "      <div class=\"row\"><span class=\"label\">ax</span><span class=\"value raw\" id=\"raw_ax\">—</span></div>\n"
    "      <div class=\"row\"><span class=\"label\">ay</span><span class=\"value raw\" id=\"raw_ay\">—</span></div>\n"
    "      <div class=\"row\"><span class=\"label\">az</span><span class=\"value raw\" id=\"raw_az\">—</span></div>\n"
    "    </section>\n"
    "    <section class=\"panel\"><p class=\"panel-title\">Attitude · calibrated</p>\n"
    "      <div class=\"row\"><span class=\"label\">Roll</span><span class=\"value filtered\" id=\"filt_roll\">—</span></div>\n"
    "      <div class=\"row\"><span class=\"label\">Pitch</span><span class=\"value filtered\" id=\"filt_pitch\">—</span></div>\n"
    "      <div class=\"row\"><span class=\"label\">Yaw</span><span class=\"value filtered\" id=\"yaw_value\">0.00°</span></div>\n"
    "    </section>\n"
    "    <section class=\"panel\"><p class=\"panel-title\">Gyroscope (°/s)</p>\n"
    "      <div class=\"row\"><span class=\"label\">gx</span><span class=\"value filtered\" id=\"gyro_gx\">—</span></div>\n"
    "      <div class=\"row\"><span class=\"label\">gy</span><span class=\"value filtered\" id=\"gyro_gy\">—</span></div>\n"
    "      <div class=\"row\"><span class=\"label\">gz</span><span class=\"value filtered\" id=\"gyro_gz\">—</span></div>\n"
    "    </section>\n"
    "    <section class=\"panel\"><p class=\"panel-title\">Movement</p>\n"
    "      <div class=\"row\"><span class=\"label\">World X</span><span class=\"value\" id=\"pos_x\">0.00</span></div>\n"
    "      <div class=\"row\"><span class=\"label\">World Z</span><span class=\"value\" id=\"pos_z\">0.00</span></div>\n"
    "      <div class=\"row\"><span class=\"label\">Heading</span><span class=\"value\" id=\"heading\">0.00°</span></div>\n"
    "    </section>\n"
    "    <section class=\"panel\"><p class=\"panel-title\">Keyboard controls</p>\n"
    "      <div class=\"controls\"><div class=\"key\"><kbd>W</kbd> Forward</div><div class=\"key\"><kbd>S</kbd> Backward</div><div class=\"key\"><kbd>A</kbd> Left</div><div class=\"key\"><kbd>D</kbd> Right</div><div class=\"key\"><kbd>R</kbd> Reset</div></div>\n"
    "      <p class=\"note\">Yaw is read from the MPU6050 gyro. Demo mode lets you test roll and pitch without connecting the sensor.</p>\n"
    "    </section>\n"
    "    <section class=\"panel\"><p class=\"panel-title\">Calibration offsets</p>\n"
    "      <div class=\"row\"><span class=\"label\">ax offset</span><span class=\"value\">0.041</span></div>\n"
    "      <div class=\"row\"><span class=\"label\">ay offset</span><span class=\"value\">0.023</span></div>\n"
    "      <div class=\"row\"><span class=\"label\">az offset</span><span class=\"value\">−0.047</span></div>\n"
    "      <div class=\"row\"><span class=\"label\">gz offset</span><span class=\"value\">1.1673</span></div>\n"
    "    </section>\n"
    "  </aside>\n"
    "</main>\n"
    "</div>\n"
    "<script src=\"https://cdnjs.cloudflare.com/ajax/libs/three.js/r128/three.min.js\"></script>\n"
    "<script>\n"
    "const viewport=document.getElementById('viewport');\n"
    "const scene=new THREE.Scene();\n"
    "scene.background=new THREE.Color('#f8fbff');\n"
    "scene.fog=new THREE.Fog('#f8fbff',13,32);\n"
    "const camera=new THREE.PerspectiveCamera(45,1,.1,100);\n"
    "const renderer=new THREE.WebGLRenderer({antialias:true,alpha:false});\n"
    "renderer.setPixelRatio(Math.min(window.devicePixelRatio||1,2));\n"
    "renderer.shadowMap.enabled=true;\n"
    "renderer.shadowMap.type=THREE.PCFSoftShadowMap;\n"
    "renderer.outputEncoding=THREE.sRGBEncoding;\n"
    "renderer.setClearColor('#f8fbff',1);\n"
    "viewport.appendChild(renderer.domElement);\n"
    "function resizeRenderer(){const w=viewport.clientWidth,h=viewport.clientHeight;if(!w||!h)return;renderer.setSize(w,h);camera.aspect=w/h;camera.updateProjectionMatrix()}\n"
    "window.addEventListener('resize',resizeRenderer);\n"
    "scene.add(new THREE.HemisphereLight(0xffffff,0xc7d2e2,2.0));\n"
    "const keyLight=new THREE.DirectionalLight(0xffffff,2.1);keyLight.position.set(5,9,6);keyLight.castShadow=true;scene.add(keyLight);\n"
    "const fillLight=new THREE.DirectionalLight(0xdbeafe,.9);fillLight.position.set(-5,4,-4);scene.add(fillLight);\n"
    "const ground=new THREE.Mesh(new THREE.PlaneGeometry(200,200),new THREE.MeshStandardMaterial({color:0xf1f5f9,roughness:1}));\n"
    "ground.rotation.x=-Math.PI/2;ground.position.y=-.82;ground.receiveShadow=true;scene.add(ground);\n"
    "const grid=new THREE.GridHelper(40,40,0xcbd5e1,0xe2e8f0);grid.position.y=-.805;scene.add(grid);\n"
    "const drone=new THREE.Group();scene.add(drone); // world position and yaw only\n"
    "const droneModel=new THREE.Group();drone.add(droneModel); // roll and pitch only\n"
    "const bodyMat=new THREE.MeshStandardMaterial({color:0x27364b,metalness:.45,roughness:.32});\n"
    "const topMat=new THREE.MeshStandardMaterial({color:0x3e526d,metalness:.35,roughness:.35});\n"
    "const armMat=new THREE.MeshStandardMaterial({color:0x334155,metalness:.4,roughness:.36});\n"
    "const orangeMat=new THREE.MeshStandardMaterial({color:0xf97316,metalness:.18,roughness:.32});\n"
    "const glassMat=new THREE.MeshStandardMaterial({color:0x60a5fa,metalness:.25,roughness:.18});\n"
    "const rubberMat=new THREE.MeshStandardMaterial({color:0x111827,roughness:.55});\n"
    "const metalMat=new THREE.MeshStandardMaterial({color:0x94a3b8,metalness:.75,roughness:.25});\n"
    "function addMesh(geo,mat,parent,x,y,z,rx=0,ry=0,rz=0){const m=new THREE.Mesh(geo,mat);m.position.set(x,y,z);m.rotation.set(rx,ry,rz);m.castShadow=true;m.receiveShadow=true;parent.add(m);return m}\n"
    "addMesh(new THREE.BoxGeometry(1.0,.24,.62),bodyMat,droneModel,0,0,0);\n"
    "addMesh(new THREE.BoxGeometry(.58,.12,.43),topMat,droneModel,-.04,.17,0);\n"
    "addMesh(new THREE.BoxGeometry(.24,.13,.28),orangeMat,droneModel,.43,.04,0); // nose points +X\n"
    "addMesh(new THREE.BoxGeometry(.18,.09,.22),glassMat,droneModel,.54,.02,0);\n"
    "addMesh(new THREE.CylinderGeometry(.12,.12,.09,24),bodyMat,droneModel,-.28,-.17,0);\n"
    "addMesh(new THREE.SphereGeometry(.105,20,12),glassMat,droneModel,.19,-.12,0); // front camera\n"
    "// Four diagonal arms, motors, propeller hubs, and two-blade propellers.\n"
    "const motorPositions=[[.66,.66],[.66,-.66],[-.66,.66],[-.66,-.66]];\n"
    "const propellers=[];\n"
    "motorPositions.forEach(([x,z],i)=>{\n"
    "  // Two rigid carbon-fiber arms cross through the frame in an X.\n"
    "  if(i===0){\n"
    "    addMesh(new THREE.BoxGeometry(1.78,.075,.095),armMat,droneModel,0,.015,0,0,Math.PI/4,0);\n"
    "    addMesh(new THREE.BoxGeometry(1.78,.075,.095),armMat,droneModel,0,.015,0,0,-Math.PI/4,0);\n"
    "  }\n"
    "  addMesh(new THREE.CylinderGeometry(.17,.19,.11,20),bodyMat,droneModel,x,.09,z);\n"
    "  addMesh(new THREE.CylinderGeometry(.105,.105,.12,20),orangeMat,droneModel,x,.19,z);\n"
    "  addMesh(new THREE.CylinderGeometry(.035,.035,.06,16),metalMat,droneModel,x,.27,z);\n"
    "  const propGroup=new THREE.Group();propGroup.position.set(x,.31,z);droneModel.add(propGroup);\n"
    "  const bladeMat=new THREE.MeshStandardMaterial({color:i%2?0x93c5fd:0xf8fafc,transparent:true,opacity:.92,roughness:.4,side:THREE.DoubleSide});\n"
    "  const blade1=addMesh(new THREE.BoxGeometry(.64,.018,.105),bladeMat,propGroup,0,0,0);\n"
    "  blade1.rotation.y=.16;\n"
    "  const blade2=addMesh(new THREE.BoxGeometry(.64,.018,.105),bladeMat,propGroup,0,0,0);\n"
    "  blade2.rotation.y=Math.PI/2+.16;\n"
    "  propellers.push(propGroup);\n"
    "});\n"
    "// Landing legs and skids\n"
    "for(const z of [-.35,.35]){\n"
    "  addMesh(new THREE.CylinderGeometry(.025,.035,.34,12),metalMat,droneModel,-.28,-.28,z*.82,0,0,-.12);\n"
    "  addMesh(new THREE.CylinderGeometry(.025,.035,.34,12),metalMat,droneModel,.28,-.28,z*.82,0,0,.12);\n"
    "  addMesh(new THREE.CylinderGeometry(.035,.035,.76,12),rubberMat,droneModel,0,-.43,z,Math.PI/2,0,0);\n"
    "}\n"
    "// Small status lights at the rear arms.\n"
    "addMesh(new THREE.SphereGeometry(.055,12,8),new THREE.MeshStandardMaterial({color:0x22c55e,emissive:0x14532d}),droneModel,-.72,.14,.67);\n"
    "addMesh(new THREE.SphereGeometry(.055,12,8),new THREE.MeshStandardMaterial({color:0xef4444,emissive:0x7f1d1d}),droneModel,-.72,.14,-.67);\n"
    "\n"
    "let droneYaw=0,droneX=0,droneZ=0,currentRoll=0,currentPitch=0,mpuYawDeg=0;\n"
    "let targetRoll=0,targetPitch=0;const ATTITUDE_SMOOTHING=0.18;\n"
    "// Sensor mounting trim: keep both at 0 when the MPU6050 board is mounted level.\n"
    "// If the board is physically mounted sideways, adjust these offsets after checking its axes.\n"
    "const ROLL_TRIM_DEG=0, PITCH_TRIM_DEG=0;\n"
    "const MOVE_SPEED=.08,keys={};\n"
    "window.addEventListener('keydown',e=>{const k=e.key.toLowerCase();if(['w','a','s','d','r'].includes(k))e.preventDefault();keys[k]=true;if(k==='r'){droneX=0;droneZ=0;droneYaw=0;mpuYawDeg=0;drone.position.set(0,0,0)}});\n"
    "window.addEventListener('keyup',e=>{keys[e.key.toLowerCase()]=false});\n"
    "function updateMovement(){\n"
    " let f=(keys.w?1:0)-(keys.s?1:0),r=(keys.d?1:0)-(keys.a?1:0);\n"
    " const wx=f*Math.cos(droneYaw)+r*Math.sin(droneYaw);\n"
    " const wz=-f*Math.sin(droneYaw)+r*Math.cos(droneYaw);\n"
    " droneX+=wx*MOVE_SPEED;droneZ+=wz*MOVE_SPEED;\n"
    " drone.position.x=droneX;drone.position.z=droneZ;\n"
    " drone.rotation.y=droneYaw;\n"
    " document.getElementById('pos_x').textContent=droneX.toFixed(2);\n"
    " document.getElementById('pos_z').textContent=droneZ.toFixed(2);\n"
    " document.getElementById('heading').textContent=THREE.MathUtils.radToDeg(droneYaw).toFixed(2)+'°';\n"
    "}\n"
    "let camAngleX=.43,camAngleY=.7,camDist=7.4,dragging=false,lastX=0,lastY=0;\n"
    "function updateCamera(){camera.position.set(drone.position.x+camDist*Math.sin(camAngleY)*Math.cos(camAngleX),drone.position.y+camDist*Math.sin(camAngleX),drone.position.z+camDist*Math.cos(camAngleY)*Math.cos(camAngleX));camera.lookAt(drone.position.x,drone.position.y,drone.position.z)}\n"
    "viewport.addEventListener('pointerdown',e=>{dragging=true;lastX=e.clientX;lastY=e.clientY;viewport.setPointerCapture?.(e.pointerId)});\n"
    "window.addEventListener('pointerup',()=>dragging=false);\n"
    "window.addEventListener('pointermove',e=>{if(!dragging)return;camAngleY-=(e.clientX-lastX)*.008;camAngleX+=(e.clientY-lastY)*.008;camAngleX=Math.max(-1.1,Math.min(1.1,camAngleX));lastX=e.clientX;lastY=e.clientY;updateCamera()});\n"
    "viewport.addEventListener('wheel',e=>{e.preventDefault();camDist=Math.max(3.5,Math.min(14,camDist+e.deltaY*.01));updateCamera()},{passive:false});\n"
    "function applyTilt(rollDeg,pitchDeg){\n"
    "  // MPU roll tilts the drone around its forward axis (model Z); pitch around its side axis (model X).\n"
    "  const correctedRoll=rollDeg-ROLL_TRIM_DEG;\n"
    "  const correctedPitch=pitchDeg-PITCH_TRIM_DEG;\n"
    "  targetRoll=THREE.MathUtils.degToRad(-correctedPitch);\n"
    "  targetPitch=THREE.MathUtils.degToRad(-correctedRoll);\n"
    "}\n"
    "function setText(id,val,digits){const el=document.getElementById(id);if(el)el.textContent=typeof val==='number'?val.toFixed(digits):'—'}\n"
    "function updateTelemetry(data){\n"
    " if(data.raw){setText('raw_ax',data.raw.ax,3);setText('raw_ay',data.raw.ay,3);setText('raw_az',data.raw.az,3)}\n"
    " if(data.filtered){\n"
    "  setText('filt_roll',data.filtered.roll,2);setText('filt_pitch',data.filtered.pitch,2);setText('yaw_value',data.filtered.yaw,2);\n"
    "  if(typeof data.filtered.yaw==='number'){mpuYawDeg=data.filtered.yaw;droneYaw=THREE.MathUtils.degToRad(mpuYawDeg);if(droneYaw>Math.PI)droneYaw-=2*Math.PI;if(droneYaw< -Math.PI)droneYaw+=2*Math.PI}\n"
    "  applyTilt(data.filtered.roll||0,data.filtered.pitch||0);\n"
    " }\n"
    " if(data.gyro){setText('gyro_gx',data.gyro.gx,2);setText('gyro_gy',data.gyro.gy,2);setText('gyro_gz',data.gyro.gz,2)}\n"
    "}\n"
    "let ws=null;\n"
    "const statusDot=document.getElementById('statusDot'),statusText=document.getElementById('statusText'),ipInput=document.getElementById('ipInput'),connectBtn=document.getElementById('connectBtn');\n"
    "function setStatus(state,text){statusDot.className='status-dot '+state;statusText.textContent=text}\n"
    "function connect(){\n"
    " if(demoToggle.checked)return;\n"
    " const ip=ipInput.value.trim();if(!ip){setStatus('','Enter ESP32 IP');return}\n"
    " if(ws)ws.close();setStatus('connecting','Connecting…');\n"
    " try{ws=new WebSocket('ws://'+ip+'/ws')}catch(err){setStatus('','Invalid address');return}\n"
    " ws.onopen=()=>{setStatus('connected','Connected');ws.send('start')};\n"
    " ws.onclose=()=>setStatus('','Disconnected');ws.onerror=()=>setStatus('','Connection error');\n"
    " ws.onmessage=e=>{try{updateTelemetry(JSON.parse(e.data))}catch(err){console.error('Bad JSON from ESP32:',e.data)}};\n"
    "}\n"
    "connectBtn.addEventListener('click',connect);ipInput.addEventListener('keydown',e=>{if(e.key==='Enter')connect()});\n"
    "const demoToggle=document.getElementById('demoToggle'),sliderGroup=document.getElementById('sliderGroup'),rollSlider=document.getElementById('rollSlider'),pitchSlider=document.getElementById('pitchSlider'),jitterSlider=document.getElementById('jitterSlider');\n"
    "let demoInterval=null;\n"
    "demoToggle.addEventListener('change',()=>{if(demoToggle.checked){if(ws){ws.close();ws=null}sliderGroup.classList.add('active');setStatus('connected','Demo mode');runDemoTick();demoInterval=setInterval(runDemoTick,50)}else{sliderGroup.classList.remove('active');clearInterval(demoInterval);demoInterval=null;setStatus('','Not connected')}});\n"
    "function runDemoTick(){\n"
    " const roll=parseFloat(rollSlider.value),pitch=parseFloat(pitchSlider.value),jitter=parseFloat(jitterSlider.value)/100;\n"
    " document.getElementById('rollSliderVal').textContent=roll+'°';document.getElementById('pitchSliderVal').textContent=pitch+'°';document.getElementById('jitterSliderVal').textContent=jitter.toFixed(2);\n"
    " const noise=()=>((Math.random()-.5)*jitter),rr=THREE.MathUtils.degToRad(roll),pr=THREE.MathUtils.degToRad(pitch);\n"
    " updateTelemetry({raw:{ax:Math.sin(pr)+noise(),ay:Math.sin(rr)+noise(),az:Math.cos(rr)*Math.cos(pr)+noise()},filtered:{roll,pitch,yaw:0},gyro:{gx:0,gy:0,gz:0}});\n"
    "}\n"
    "[rollSlider,pitchSlider,jitterSlider].forEach(s=>s.addEventListener('input',runDemoTick));\n"
    "function animate(){requestAnimationFrame(animate);updateMovement();droneModel.rotation.x+= (targetRoll-droneModel.rotation.x)*ATTITUDE_SMOOTHING;droneModel.rotation.z+= (targetPitch-droneModel.rotation.z)*ATTITUDE_SMOOTHING;updateCamera();propellers.forEach((p,i)=>p.rotation.y+=i%2?.10:-.10);renderer.render(scene,camera)}\n"
    "resizeRenderer();updateCamera();animate();\n"
    "</script>\n"
    "</body>\n"
    "</html>";




esp_err_t root(httpd_req_t *req)
{
    httpd_resp_set_type(req,"text/html");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    httpd_resp_send(req, html_page, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}


esp_err_t ws_handler(httpd_req_t *req)
{
    // Always capture the server handle and client FD on ANY valid WebSocket event
    ws_server = req->handle;
    ws_client_fd = httpd_req_to_sockfd(req);

    if (req->method == HTTP_GET) {
        ESP_LOGI("WS", "Handshake done, client connected on fd=%d", ws_client_fd);
        return ESP_OK;
    }

    httpd_ws_frame_t ws_pkt = {0};
    ws_pkt.type = HTTPD_WS_TYPE_TEXT;

    esp_err_t ret = httpd_ws_recv_frame(req, &ws_pkt, 0);
    if (ret != ESP_OK) {
        ws_client_fd = -1;
        return ret;
    }

    if (ws_pkt.len > 0) {
        uint8_t *buf = calloc(1, ws_pkt.len + 1);
        if (!buf) return ESP_ERR_NO_MEM;
        ws_pkt.payload = buf;
        ret = httpd_ws_recv_frame(req, &ws_pkt, ws_pkt.len);
        if (ret == ESP_OK) {
            ESP_LOGI("WS", "Received trigger from browser: %s (fd=%d)", (char *)buf, ws_client_fd);
        }
        free(buf);
        if (ret != ESP_OK) {
            ws_client_fd = -1;
            return ret;
        }
    }

    if (ws_pkt.type == HTTPD_WS_TYPE_CLOSE) {
        ESP_LOGI("WS", "Client closed connection");
        ws_client_fd = -1;
    }

    return ESP_OK;
}


static i2c_master_dev_handle_t mpu_handle;

void init_mpu(void)
{
    i2c_master_bus_config_t bus_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_NUM_0,
        .scl_io_num = SCL,
        .sda_io_num = SDA,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus_handle;
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_config, &bus_handle));

    i2c_device_config_t i2c_device = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = MPU_address,
        .scl_speed_hz = 400000,
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus_handle, &i2c_device, &mpu_handle));

    uint8_t wakeup_cmd[2] = {0x6B, 0x00};
    ESP_ERROR_CHECK(i2c_master_transmit(mpu_handle, wakeup_cmd, sizeof(wakeup_cmd), -1));
}


void webserver(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    httpd_handle_t server = NULL;

    if (httpd_start(&server, &config) == ESP_OK)
    {
        httpd_uri_t uri1 = {
            .uri = "/",
            .method = HTTP_GET,
            .handler = root,
        };
        httpd_uri_t uri2 = {
        .uri = "/ws",
        .method = HTTP_GET,
        .handler = ws_handler,
        .is_websocket = true,
};
        httpd_register_uri_handler(server, &uri1);
        httpd_register_uri_handler(server, &uri2);
        return;
    }
    printf("no webpage available\n");
    return;
}


void mpu_task(void *parameter)
{
    char json[256];
    const float ax_offset = 0.041f;
    const float ay_offset = 0.023f;
    const float az_offset = -0.047f;
    const float gx_offset = 0.1357f;
    const float gy_offset = -0.6682f;
    const float gz_offset = 1.1673f;
    static float yaw = 0.0f;
    static int64_t previous_time = 0;

    if (previous_time == 0)
    {
        previous_time = esp_timer_get_time() / 1000;
    }
    while (1)
    {
        uint8_t reg = 0x3B;
        uint8_t data[14];
        esp_err_t ret = i2c_master_transmit_receive(mpu_handle, &reg, sizeof(reg), data, sizeof(data), -1);

        if (ret == ESP_OK)
        {
            int16_t x = (data[0] << 8) | data[1];
            int16_t y = (data[2] << 8) | data[3];
            int16_t z = (data[4] << 8) | data[5];


            float ax = x / 16384.0f;
            float ay = y / 16384.0f;
            float az = z / 16384.0f;

            float ax_cal = ax - ax_offset;
            float ay_cal = ay - ay_offset;
            float az_cal = az - az_offset;
            int16_t gx = (int16_t)((data[8] << 8) | data[9]);

            int16_t gy = (int16_t)((data[10] << 8) | data[11]);

            int16_t gz = (int16_t)((data[12] << 8) | data[13]);

            float roll = atan2f(
                ay_cal,
                az_cal
            ) * 57.2957795f;

            float pitch = atan2f(
                -ax_cal,
                sqrtf(
                    ay_cal * ay_cal +
                    az_cal * az_cal
                )
            ) * 57.2957795f;

            float gx_dps = gx / 131.0f;
            float gy_dps = gy / 131.0f;
            float gz_dps = gz / 131.0f;

            gx_dps -= gx_offset;
            gy_dps -= gy_offset;
            gz_dps -= gz_offset;
            int64_t current_time = esp_timer_get_time() / 1000;

            float dt = (current_time - previous_time) / 1000.0f;

            previous_time = current_time;
            if (dt <= 0.0f || dt > 1.0f)
            {
                dt = 0.05f;
            }
            yaw = yaw + (gz_dps * dt);
            if (yaw > 180.0f)
            {
                yaw -= 360.0f;
            }

            if (yaw < -180.0f)
            {
                yaw += 360.0f;
            }
            if (ws_client_fd >= 0)
            {
                snprintf(json, sizeof(json),"{\"raw\":{\"ax\":%.3f,\"ay\":%.3f,\"az\":%.3f},"
                "\"filtered\":{\"roll\":%.2f,\"pitch\":%.2f,\"yaw\":%.2f},"
                "\"gyro\":{\"gx\":%.2f,\"gy\":%.2f,\"gz\":%.2f}}",
                ax_cal,ay_cal,az_cal,roll,pitch,yaw,gx_dps,gy_dps,gz_dps);

                httpd_ws_frame_t ws_packet;
                memset(&ws_packet, 0, sizeof(ws_packet));
                ws_packet.payload = (uint8_t *)json;
                ws_packet.len = strlen(json);
                ws_packet.type = HTTPD_WS_TYPE_TEXT;
                ws_packet.final = true;

                esp_err_t err = httpd_ws_send_frame_async(ws_server, ws_client_fd, &ws_packet);
                if (err != ESP_OK)
                {
                    ESP_LOGW("WS", "Send failed");
                    ws_client_fd = -1;
                }
            }
        }
        else
        {
            ESP_LOGW("MPU", "I2C read failed");
        }

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}


void event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGI("WIFI", "Disconnected, retrying...");
        esp_wifi_connect();
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
        ESP_LOGI("WIFI", "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));
        webserver();
    }
}

void wifi_init_sta(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_netif_create_default_wifi_sta();

    wifi_init_config_t wifi_config = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&wifi_config));

    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL, &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(
        IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL, &instance_got_ip));

    wifi_config_t sta_config = {
        .sta = {
            .ssid = username,
            .password = wifi_password,
            .threshold.authmode = WIFI_AUTH_WPA2_PSK,
        }
    };

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &sta_config));
    ESP_ERROR_CHECK(esp_wifi_start());
}


void app_main(void)
{
    esp_err_t nvs = nvs_flash_init();
    if (nvs != ESP_OK) {
        ESP_LOGE("NVS", "NVS is not initialized: %s", esp_err_to_name(nvs));
        return;
    }

    printf("nvs is initilized wifi is starting \n");
    init_mpu();
    wifi_init_sta();   // sta instead of ap
    xTaskCreate(mpu_task, "mpu_task", 4096, NULL, 5, NULL);
}