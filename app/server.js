const express = require('express');
const mqtt = require('mqtt');
const cors = require('cors');
const http = require('http');
const ExpressSSE = require('express-sse'); // 新增

const app = express();
const server = http.createServer(app);
const port = 3000;
const sse = new ExpressSSE(); // 初始化SSE

app.use(cors());
app.use(express.json());

// MQTT配置（根据实际修改）
const mqttConfig = {
  host: 'localhost',
  port: 1883,
  username: 'admin',
  password: 'liu060423'
};

const mqttClient = mqtt.connect(`mqtt://${mqttConfig.host}:${mqttConfig.port}`, {
  username: mqttConfig.username,
  password: mqttConfig.password,
  clientId: `proxy_${Date.now()}`,
  clean: true,
  keepalive: 10,
});

mqttClient.on('connect', () => {
  console.log('已连接到 MQTT 服务器');
});

mqttClient.on('error', (err) => {
  console.error('MQTT 连接错误:', err);
});

// 订阅API
app.post('/subscribe', (req, res) => {
  const { topic, qos = 0 } = req.body;
  mqttClient.subscribe(topic, { qos }, (err) => {
    if (err) {
      console.error('订阅失败:', err);
      return res.status(500).json({ error: '订阅失败' });
    }
    res.json({ success: true, topic });
  });
});

// 发布API
app.post('/publish', (req, res) => {
  const { topic, payload, qos = 0, retain = false } = req.body;
  mqttClient.publish(topic, payload, { qos, retain }, (err) => {
    if (err) {
      console.error('发布失败:', err);
      return res.status(500).json({ error: '发布失败' });
    }
    res.json({ success: true, topic });
  });
});

// 新增：SSE接口，用于向前端推送MQTT消息
app.get('/events', (req, res) => {
  sse.init(req, res);
});

// 新增：MQTT收到消息时，通过SSE广播给前端
mqttClient.on('message', (topic, payload) => {
  const message = { topic, payload: payload.toString() };
  sse.send(message); // 推送消息
  console.log(`SSE广播: ${topic} - ${payload}`);
});

server.listen(port, () => {
  console.log(`代理服务器运行在 http://localhost:${port}`);
});