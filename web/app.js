        let accelData = { x: [], y: [], z: [], labels: [] };
        let gyroData = { x: [], y: [], z: [], labels: [] };
        let proximityData = { front: [], rear: [], labels: [] };
        let pointIndex = 0;

        const accelCtx = document.getElementById('accelChart').getContext('2d');
        const accelChart = new Chart(accelCtx, {
            type: 'line',
            data: {
                labels: accelData.labels,
                datasets: [
                    { label: 'Accel X (G)', data: accelData.x, borderColor: '#FF6384', fill: false },
                    { label: 'Accel Y (G)', data: accelData.y, borderColor: '#36A2EB', fill: false },
                    { label: 'Accel Z (G)', data: accelData.z, borderColor: '#FFCE56', fill: false }
                ]
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                scales: {
                    x: { title: { display: true, text: 'Sample Index' } },
                    y: { title: { display: true, text: 'Acceleration (G)' } }
                }
            }
        });

        const gyroCtx = document.getElementById('gyroChart').getContext('2d');
        const gyroChart = new Chart(gyroCtx, {
            type: 'line',
            data: {
                labels: gyroData.labels,
                datasets: [
                    { label: 'Gyro X (d/s)', data: gyroData.x, borderColor: '#4BC0C0', fill: false },
                    { label: 'Gyro Y (d/s)', data: gyroData.y, borderColor: '#9966FF', fill: false },
                    { label: 'Gyro Z (d/s)', data: gyroData.z, borderColor: '#FF9F40', fill: false }
                ]
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                scales: {
                    x: { title: { display: true, text: 'Sample Index' } },
                    y: { title: { display: true, text: 'Angular Velocity (d/s)' } }
                }
            }
        });

        const proximityCtx = document.getElementById('proximityChart').getContext('2d');
        const proximityChart = new Chart(proximityCtx, {
            type: 'line',
            data: {
                labels: proximityData.labels,
                datasets: [
                    { label: 'Front Proximity (cm)', data: proximityData.front, borderColor: '#36A2EB', fill: false },
                    { label: 'Rear Proximity (cm)', data: proximityData.rear, borderColor: '#FF6384', fill: false }
                ]
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                scales: {
                    x: { title: { display: true, text: 'Sample Index' } },
                    y: { title: { display: true, text: 'Distance (cm)' } }
                }
            }
        });

        // Control: every state-changing route is a POST carrying the API token.
        // The token lives in localStorage (per browser); storage can be off, so
        // every access is guarded and the field still works for the session.
        let apiToken = '';
        try { apiToken = localStorage.getItem('apiToken') || ''; } catch (e) {}
        document.getElementById('apiToken').value = apiToken;
        function saveToken(v) {
            apiToken = v;
            try { localStorage.setItem('apiToken', v); } catch (e) {}
            document.getElementById('tokenStatus').innerText = '';
        }
        // SHA-256 / HMAC-SHA256 in plain JS: a page served over http:// has no
        // crypto.subtle. The twin of lib/beskar_core/src/hmac_sha256.h, checked
        // against the same vectors (tools/check_page_hmac.mjs).
        function beskarSha256(bytes) {
            const K = [0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
                0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
                0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
                0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
                0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
                0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
                0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
                0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2];
            const H = [0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19];
            const n = bytes.length, total = ((n + 9 + 63) >> 6) << 6;
            const m = new Uint8Array(total); m.set(bytes); m[n] = 0x80;
            const bits = n * 8, dv = new DataView(m.buffer);
            dv.setUint32(total - 8, Math.floor(bits / 0x100000000)); dv.setUint32(total - 4, bits >>> 0);
            const w = new Uint32Array(64), r = (x, k) => (x >>> k) | (x << (32 - k));
            for (let o = 0; o < total; o += 64) {
                for (let i = 0; i < 16; i++) w[i] = dv.getUint32(o + 4 * i);
                for (let i = 16; i < 64; i++) {
                    const s0 = r(w[i-15], 7) ^ r(w[i-15], 18) ^ (w[i-15] >>> 3);
                    const s1 = r(w[i-2], 17) ^ r(w[i-2], 19) ^ (w[i-2] >>> 10);
                    w[i] = (w[i-16] + s0 + w[i-7] + s1) >>> 0;
                }
                let [a, b, c, d, e, f, g, h] = H;
                for (let i = 0; i < 64; i++) {
                    const t1 = (h + (r(e, 6) ^ r(e, 11) ^ r(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i]) >>> 0;
                    const t2 = ((r(a, 2) ^ r(a, 13) ^ r(a, 22)) + ((a & b) ^ (a & c) ^ (b & c))) >>> 0;
                    h = g; g = f; f = e; e = (d + t1) >>> 0; d = c; c = b; b = a; a = (t1 + t2) >>> 0;
                }
                H[0] = (H[0] + a) >>> 0; H[1] = (H[1] + b) >>> 0; H[2] = (H[2] + c) >>> 0; H[3] = (H[3] + d) >>> 0;
                H[4] = (H[4] + e) >>> 0; H[5] = (H[5] + f) >>> 0; H[6] = (H[6] + g) >>> 0; H[7] = (H[7] + h) >>> 0;
            }
            const out = new Uint8Array(32), ov = new DataView(out.buffer);
            H.forEach((v, i) => ov.setUint32(4 * i, v));
            return out;
        }
        function beskarHmacHex(key, msg) {
            const enc = new TextEncoder();
            let k = enc.encode(key);
            if (k.length > 64) k = beskarSha256(k);
            const kb = new Uint8Array(64); kb.set(k);
            const m = enc.encode(msg);
            const inner = new Uint8Array(64 + m.length);
            for (let i = 0; i < 64; i++) inner[i] = kb[i] ^ 0x36;
            inner.set(m, 64);
            const ih = beskarSha256(inner);
            const outer = new Uint8Array(96);
            for (let i = 0; i < 64; i++) outer[i] = kb[i] ^ 0x5c;
            outer.set(ih, 64);
            return Array.from(beskarSha256(outer), b => b.toString(16).padStart(2, '0')).join('');
        }
        // The uri the board MACs: path, then each query argument in order, decoded.
        function canonicalUri(url) {
            const u = new URL(url, location.href);
            const parts = [];
            u.searchParams.forEach((v, k) => parts.push(k + '=' + v));
            return u.pathname + (parts.length ? '?' + parts.join('&') : '');
        }
        async function control(url) {
            const nonceRes = await fetch('/nonce', { cache: 'no-store' });
            if (!nonceRes.ok) throw new Error(`${nonceRes.status}: no nonce from the board`);
            const nonce = (await nonceRes.text()).trim();
            const mac = beskarHmacHex(apiToken, nonce + '\n' + canonicalUri(url));
            const response = await fetch(url, { method: 'POST', headers: { 'X-Api-Nonce': nonce, 'X-Api-Mac': mac } });
            if (response.status === 401) {
                document.getElementById('tokenStatus').innerText = 'Refused: the API token is missing or wrong.';
                throw new Error('401: API token missing or wrong');
            }
            if (!response.ok) throw new Error(`${response.status}: ${await response.text()}`);
            document.getElementById('tokenStatus').innerText = '';
            return response;
        }

        // A sensor that read NaN arrives as null (valid JSON); show a dash, not a crash.
        function fmt(v, d) { return (v === null || v === undefined) ? '\u2014' : v.toFixed(d); }

        async function fetchSensorData() {
            try {
                const response = await fetch('/sensors');
                const data = await response.json();
                document.getElementById('frontProximity').innerText = fmt(data.frontProximityCm, 1);
                document.getElementById('rearProximity').innerText = fmt(data.rearProximityCm, 1);
                document.getElementById('accelX').innerText = fmt(data.accelX, 2);
                document.getElementById('accelY').innerText = fmt(data.accelY, 2);
                document.getElementById('accelZ').innerText = fmt(data.accelZ, 2);
                document.getElementById('gyroX').innerText = fmt(data.gyroX, 2);
                document.getElementById('gyroY').innerText = fmt(data.gyroY, 2);
                document.getElementById('gyroZ').innerText = fmt(data.gyroZ, 2);
                document.getElementById('temperature').innerText = fmt(data.temperature, 1);
                document.getElementById('hallA').innerText = data.hall_state_a;
                document.getElementById('hallB').innerText = data.hall_state_b;
                document.getElementById('hallC').innerText = data.hall_state_c;
                document.getElementById('bldcRPM').innerText = fmt(data.bldc_rpm, 0);
                document.getElementById('bldcVoltage').innerText = fmt(data.bldcVoltage, 2);
                document.getElementById('bldcCurrent').innerText = fmt(data.bldcCurrent, 2);
                document.getElementById('hbridge1Voltage').innerText = fmt(data.hbridge1Voltage, 2);
                document.getElementById('hbridge1Current').innerText = fmt(data.hbridge1Current, 2);
                document.getElementById('hbridge2Voltage').innerText = fmt(data.hbridge2Voltage, 2);
                document.getElementById('hbridge2Current').innerText = fmt(data.hbridge2Current, 2);
                document.getElementById('power24vVoltage').innerText = fmt(data.power24vVoltage, 2);
                document.getElementById('power24vCurrent').innerText = fmt(data.power24vCurrent, 2);
                document.getElementById('fwVersion').innerText = data.fw;

                // Update graph data with incremental x-axis values
                accelData.labels.push(pointIndex);
                accelData.x.push(data.accelX);
                accelData.y.push(data.accelY);
                accelData.z.push(data.accelZ);
                gyroData.labels.push(pointIndex);
                gyroData.x.push(data.gyroX);
                gyroData.y.push(data.gyroY);
                gyroData.z.push(data.gyroZ);
                proximityData.labels.push(pointIndex);
                proximityData.front.push(data.frontProximityCm);
                proximityData.rear.push(data.rearProximityCm);
                pointIndex++;

                // Flush and reset data after 60 points
                if (accelData.x.length >= 60) {
                    accelData.labels = [0];
                    accelData.x = [data.accelX];
                    accelData.y = [data.accelY];
                    accelData.z = [data.accelZ];
                    gyroData.labels = [0];
                    gyroData.x = [data.gyroX];
                    gyroData.y = [data.gyroY];
                    gyroData.z = [data.gyroZ];
                    proximityData.labels = [0];
                    proximityData.front = [data.frontProximityCm];
                    proximityData.rear = [data.rearProximityCm];
                    pointIndex = 1;
                }

                accelChart.data.labels = accelData.labels;
                accelChart.data.datasets[0].data = accelData.x;
                accelChart.data.datasets[1].data = accelData.y;
                accelChart.data.datasets[2].data = accelData.z;
                accelChart.update();

                gyroChart.data.labels = gyroData.labels;
                gyroChart.data.datasets[0].data = gyroData.x;
                gyroChart.data.datasets[1].data = gyroData.y;
                gyroChart.data.datasets[2].data = gyroData.z;
                gyroChart.update();

                proximityChart.data.labels = proximityData.labels;
                proximityChart.data.datasets[0].data = proximityData.front;
                proximityChart.data.datasets[1].data = proximityData.rear;
                proximityChart.update();
            } catch (error) {
                console.error('Error fetching sensor data:', error);
            }
        }

        function toggleButtonActive(buttonId, isActive) {
            const btn = document.getElementById(buttonId);
            if (isActive) {
                btn.classList.add('active');
            } else {
                btn.classList.remove('active');
            }
        }

        function resetButtonStates() {
            toggleButtonActive('bldcToggleBtn', false);
            toggleButtonActive('bldcForwardBtn', false);
            toggleButtonActive('bldcReverseBtn', false);
            toggleButtonActive('bldcBrakeBtn', false);
            toggleButtonActive('bldcReleaseBrakeBtn', false);
            toggleButtonActive('m1StopBtn', true);
            toggleButtonActive('m1FwdBtn', false);
            toggleButtonActive('m1RevBtn', false);
            toggleButtonActive('m2StopBtn', true);
            toggleButtonActive('m2FwdBtn', false);
            toggleButtonActive('m2RevBtn', false);
            document.getElementById('bldcSpeed').value = 0;
            document.getElementById('bldcSpeedValue').innerText = '0';
            document.getElementById('l298M1Speed').value = 0;
            document.getElementById('l298M1SpeedValue').innerText = '0';
            document.getElementById('l298M2Speed').value = 0;
            document.getElementById('l298M2SpeedValue').innerText = '0';
        }

        async function emergencyStop() {
            try {
                await control('/emergency_stop');
                console.log('Emergency Stop activated.');
                alert('All motors stopped!');
                resetButtonStates();
                toggleButtonActive('emergencyStopBtn', true);
            } catch (error) {
                console.error('Error during emergency stop:', error);
                alert('Emergency Stop failed! Check console for errors.');
            }
        }

        async function setBldcDirection(forward) {
            const direction = forward ? 'forward' : 'reverse';
            try {
                await control(`/bldc?direction=${direction}`);
                console.log(`BLDC direction set to: ${direction}`);
                toggleButtonActive('bldcForwardBtn', forward);
                toggleButtonActive('bldcReverseBtn', !forward);
            } catch (error) {
                console.error('Error setting BLDC direction:', error);
            }
        }

        async function setBldcSpeed(speed) {
            document.getElementById('bldcSpeedValue').innerText = speed;
            try {
                await control(`/bldc?speed=${speed}`);
                console.log(`BLDC speed set to: ${speed}`);
            } catch (error) {
                console.error('Error setting BLDC speed:', error);
            }
        }

        async function toggleBldcEnable() {
            try {
                await control('/bldc?enable=toggle');
                console.log('BLDC enable toggled.');
                toggleButtonActive('bldcToggleBtn', true);
                setTimeout(() => toggleButtonActive('bldcToggleBtn', false), 500);
            } catch (error) {
                console.error('Error toggling BLDC enable:', error);
            }
        }

        async function applyBldcBrake() {
            try {
                await control('/bldc?brake=apply');
                console.log('BLDC brake applied.');
                toggleButtonActive('bldcBrakeBtn', true);
                toggleButtonActive('bldcReleaseBrakeBtn', false);
            } catch (error) {
                console.error('Error applying BLDC brake:', error);
            }
        }

        async function releaseBldcBrake() {
            try {
                await control('/bldc?brake=release');
                console.log('BLDC brake released.');
                toggleButtonActive('bldcBrakeBtn', false);
                toggleButtonActive('bldcReleaseBrakeBtn', true);
            } catch (error) {
                console.error('Error releasing BLDC brake:', error);
            }
        }

        async function setL298MotorSpeed(motorNum, speed) {
            document.getElementById(`l298M${motorNum}SpeedValue`).innerText = speed;
            try {
                await control(`/l298_m${motorNum}?speed=${speed}`);
                console.log(`L298 Motor ${motorNum} speed set to: ${speed}`);
            } catch (error) {
                console.error(`Error setting L298 Motor ${motorNum} speed:`, error);
            }
        }

        async function setL298Motor1(speed, forward) {
            const direction = forward ? 'forward' : 'reverse';
            try {
                await control(`/l298_m1?speed=${speed}&direction=${direction}`);
                console.log(`L298 Motor 1 set to: Speed ${speed}, Direction ${direction}`);
                toggleButtonActive('m1StopBtn', speed === 0);
                toggleButtonActive('m1FwdBtn', forward && speed > 0);
                toggleButtonActive('m1RevBtn', !forward && speed > 0);
            } catch (error) {
                console.error('Error setting L298 Motor 1:', error);
            }
        }

        async function setL298Motor2(speed, forward) {
            const direction = forward ? 'forward' : 'reverse';
            try {
                await control(`/l298_m2?speed=${speed}&direction=${direction}`);
                console.log(`L298 Motor 2 set to: Speed ${speed}, Direction ${direction}`);
                toggleButtonActive('m2StopBtn', speed === 0);
                toggleButtonActive('m2FwdBtn', forward && speed > 0);
                toggleButtonActive('m2RevBtn', !forward && speed > 0);
            } catch (error) {
                console.error('Error setting L298 Motor 2:', error);
            }
        }

        async function calibrateImu() {
            try {
                alert("Starting IMU calibration. Please keep the robot still and flat for a few seconds...");
                const response = await control('/calibrate_imu');
                const result = await response.text();
                console.log('IMU Calibration:', result);
                alert("IMU Calibration complete! Check serial monitor for details.");
                fetchSensorData();
                toggleButtonActive('calibrateImuBtn', true);
                setTimeout(() => toggleButtonActive('calibrateImuBtn', false), 500);
            } catch (error) {
                console.error('Error during IMU calibration:', error);
                alert("IMU Calibration failed! Check console for errors.");
            }
        }

        setInterval(fetchSensorData, 500);
        fetchSensorData();
