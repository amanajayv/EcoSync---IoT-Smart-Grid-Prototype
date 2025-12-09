import { useState, useEffect } from 'react'
import mqtt from 'mqtt'
import './App.css'

function App() {
  const [connectStatus, setConnectStatus] = useState('Disconnected');
  const [gridData, setGridData] = useState({ nodes: [], total_load_kw: 0 });

  // 1. CONNECT TO HIVEMQ VIA WEBSOCKETS (Port 8000)
  const MQTT_BROKER = 'ws://broker.hivemq.com:8000/mqtt';
  const MQTT_TOPIC = 'ecosync/grid/status';

  useEffect(() => {
    console.log("Connecting to MQTT broker...");
    const client = mqtt.connect(MQTT_BROKER);

    client.on('connect', () => {
      setConnectStatus('Connected');
      console.log('MQTT Connected!');
      client.subscribe(MQTT_TOPIC);
    });

    client.on('message', (topic, message) => {
      try {
        const payload = JSON.parse(message.toString());
        setGridData(payload);
      } catch (error) {
        console.error("Error parsing JSON:", error);
      }
    });

    return () => {
      if (client) client.end();
    };
  }, []);

  return (
    <div className="dashboard-container">
      <header className="header">
        <h1>⚡ EcoSync Grid Monitor</h1>
        <div className="status-bar">
          <span className={`badge ${connectStatus === 'Connected' ? 'green' : 'red'}`}>
            {connectStatus}
          </span>
          <span className="badge gray">
            Total Load: {gridData.total_load_kw ? parseFloat(gridData.total_load_kw).toFixed(2) : 0} kW
          </span>
        </div>
      </header>

      <main className="grid-layout">
        {gridData.nodes && gridData.nodes.length > 0 ? (
          gridData.nodes.map((node) => (
            <div key={node.id} className="node-card">
              <div className="card-header">
                <h3>Node #{node.id}</h3>
                <div className={`status-dot ${node.v < 215 ? 'danger' : 'safe'}`}></div>
              </div>
              <div className="stats">
                <p>Voltage: <strong>{parseFloat(node.v).toFixed(1)} V</strong></p>
                <p>Power: <strong>{Math.round(node.p)} W</strong></p>
              </div>
            </div>
          ))
        ) : (
          <div className="waiting-msg">
            <p>Waiting for live data...</p>
            <small>(Ensure Wokwi Simulator is running!)</small>
          </div>
        )}
      </main>
    </div>
  )
}

export default App