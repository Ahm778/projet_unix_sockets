// Configuration
const API_BASE_URL = window.location.origin;
let socket = null;
let systemState = {};
let startTime = new Date();

// Fonction simplifiée pour afficher des messages
function showMessage(type, message) {
    const icon = {
        'success': '✅',
        'error': '❌',
        'info': 'ℹ️',
        'warning': '⚠️'
    }[type] || 'ℹ️';
    
    console.log(`${icon} ${message}`);
    addActivityEntry(message, type);
}

// DOM Elements
const elements = {
    serverCount: document.getElementById('server-count'),
    flowCount: document.getElementById('flow-count'),
    uptime: document.getElementById('uptime'),
    activityLog: document.getElementById('activity-log'),
    currentTime: document.getElementById('current-time')
};

// Initialisation
function init() {
    updateCurrentTime();
    setInterval(updateCurrentTime, 1000);
    setInterval(updateUptime, 1000);
    connectWebSocket();
    loadSystemStatus();
    
    // Ajouter un message d'accueil
    addActivityEntry('Interface web initialisée', 'system');
    showMessage('info', 'Bienvenue sur le dashboard');
}

// Mettre à jour l'heure actuelle
function updateCurrentTime() {
    const now = new Date();
    elements.currentTime.textContent = now.toLocaleString('fr-FR', {
        weekday: 'long',
        year: 'numeric',
        month: 'long',
        day: 'numeric',
        hour: '2-digit',
        minute: '2-digit',
        second: '2-digit'
    });
}

// Mettre à jour l'uptime
function updateUptime() {
    const now = new Date();
    const diff = Math.floor((now - startTime) / 1000);
    const hours = Math.floor(diff / 3600);
    const minutes = Math.floor((diff % 3600) / 60);
    elements.uptime.textContent = `${hours.toString().padStart(2, '0')}:${minutes.toString().padStart(2, '0')}`;
}

// Connexion WebSocket
function connectWebSocket() {
    socket = io();
    
    socket.on('connect', () => {
        addActivityEntry('Connecté au serveur de contrôle', 'connect');
        showMessage('success', 'Connecté au serveur');
    });
    
    socket.on('disconnect', () => {
        addActivityEntry('Déconnecté du serveur', 'disconnect');
        showMessage('warning', 'Déconnecté du serveur');
    });
    
    socket.on('system_update', (data) => {
        systemState = data;
        updateDashboard();
    });
    
    socket.on('flow_update', (data) => {
        addActivityEntry(`${data.type}: ${data.request} → ${data.response}`, 'request');
        updateFlowStats();
    });
    
    socket.on('server_log', (data) => {
        addServerLog(data.server, data.message);
    });
    
    socket.on('server_stopped', (data) => {
        updateServerStatus(data.server, 'stopped');
        addActivityEntry(`Serveur ${data.server} arrêté`, 'server');
        showMessage('warning', `Serveur ${data.server} arrêté`);
    });
}

// Charger le statut du système
async function loadSystemStatus() {
    try {
        const response = await fetch(`${API_BASE_URL}/api/status`);
        systemState = await response.json();
        updateDashboard();
    } catch (error) {
        console.error('Erreur:', error);
        showMessage('error', 'Impossible de charger le statut du système');
    }
}

// Mettre à jour le dashboard
function updateDashboard() {
    if (!systemState.servers) return;
    
    // Compter les serveurs actifs
    let activeServers = 0;
    
    // Servers principaux
    for (const [serverId, serverInfo] of Object.entries(systemState.servers)) {
        if (serverId === 'multiservice' && typeof serverInfo === 'object') {
            // Compter les sous-services multiservice
            for (const serviceInfo of Object.values(serverInfo)) {
                if (serviceInfo.status === 'running') {
                    activeServers++;
                }
            }
        } else if (serverInfo.status === 'running') {
            activeServers++;
        }
    }
    
    elements.serverCount.textContent = activeServers;
    elements.flowCount.textContent = systemState.flow ? systemState.flow.length : 0;
    
    // Mettre à jour chaque serveur
    updateAllServerStatus();
    
    // Mettre à jour les statistiques
    updateStats();
}

// Mettre à jour tous les statuts de serveurs
function updateAllServerStatus() {
    if (!systemState.servers) return;
    
    for (const [serverId, serverInfo] of Object.entries(systemState.servers)) {
        if (serverId === 'multiservice' && typeof serverInfo === 'object') {
            // Mettre à jour les sous-services
            for (const [serviceId, serviceInfo] of Object.entries(serverInfo)) {
                updateSubService(serviceId, serviceInfo.status);
            }
        } else {
            updateServerStatus(serverId, serverInfo.status);
        }
    }
}

// Mettre à jour le statut d'un serveur
function updateServerStatus(serverId, status) {
    const serverCard = document.getElementById(`server-${serverId}`);
    if (!serverCard) return;
    
    const statusBadge = serverCard.querySelector('.status-badge');
    if (statusBadge) {
        const isRunning = status === 'running';
        statusBadge.className = `status-badge ${isRunning ? 'status-running' : 'status-stopped'}`;
        statusBadge.innerHTML = `<i class="fas fa-circle"></i> ${isRunning ? 'En cours' : 'Arrêté'}`;
        
        // Mettre à jour la couleur
        const icon = statusBadge.querySelector('i');
        if (icon) {
            icon.style.color = isRunning ? '#00b894' : '#d63031';
        }
    }
}

// Mettre à jour un sous-service
function updateSubService(serviceId, status) {
    const subService = document.getElementById(`sub-${serviceId}`);
    if (subService) {
        const isRunning = status === 'running';
        subService.style.borderColor = isRunning ? '#00b894' : '#dfe6e9';
        subService.style.background = isRunning ? '#f0fff4' : 'white';
    }
}

// Démarrer un serveur
async function startServer(serverType) {
    showLoading(serverType);
    
    try {
        const response = await fetch(`${API_BASE_URL}/api/start/${serverType}`);
        const data = await response.json();
        
        if (data.success) {
            showMessage('success', data.message);
            addActivityEntry(`Serveur ${serverType} démarré`, 'server');
            if (socket) socket.emit('request_update');
        } else {
            showMessage('error', data.message || 'Erreur lors du démarrage');
        }
    } catch (error) {
        console.error('Erreur:', error);
        showMessage('error', 'Erreur de connexion');
    } finally {
        hideLoading(serverType);
    }
}

// Arrêter un serveur
async function stopServer(serverType) {
    showLoading(serverType);
    
    try {
        const response = await fetch(`${API_BASE_URL}/api/stop/${serverType}`);
        const data = await response.json();
        
        if (data.success) {
            showMessage('success', data.message);
            addActivityEntry(`Serveur ${serverType} arrêté`, 'server');
            if (socket) socket.emit('request_update');
        } else {
            showMessage('error', data.message || 'Erreur lors de l\'arrêt');
        }
    } catch (error) {
        console.error('Erreur:', error);
        showMessage('error', 'Erreur de connexion');
    } finally {
        hideLoading(serverType);
    }
}

// Démarrer tous les serveurs multiservice
function startMultiservice() {
    const services = ['proxy', 'date', 'files', 'content', 'stats'];
    
    services.forEach(service => {
        startServer(`multiservice_${service}`);
    });
    
    addActivityEntry('Système multiservice démarré', 'multiservice');
    showMessage('info', 'Démarrage de tous les services multiservice...');
}

// Arrêter tous les serveurs multiservice
function stopMultiservice() {
    const services = ['proxy', 'date', 'files', 'content', 'stats'];
    
    services.forEach(service => {
        stopServer(`multiservice_${service}`);
    });
    
    addActivityEntry('Système multiservice arrêté', 'multiservice');
    showMessage('info', 'Arrêt de tous les services multiservice...');
}

// Arrêter tous les serveurs
function stopAllServers() {
    if (!confirm('Êtes-vous sûr de vouloir arrêter tous les serveurs ?')) {
        return;
    }
    
    if (systemState.servers) {
        Object.keys(systemState.servers).forEach(serverType => {
            if (serverType === 'multiservice' && typeof systemState.servers[serverType] === 'object') {
                // Arrêter tous les sous-services
                Object.keys(systemState.servers[serverType]).forEach(serviceId => {
                    if (systemState.servers[serverType][serviceId].status === 'running') {
                        stopServer(`multiservice_${serviceId}`);
                    }
                });
            } else if (systemState.servers[serverType].status === 'running') {
                stopServer(serverType);
            }
        });
    }
    
    addActivityEntry('Tous les serveurs arrêtés', 'system');
    showMessage('warning', 'Arrêt de tous les serveurs...');
}

// Ajouter une entrée d'activité
function addActivityEntry(message, type = 'info') {
    const now = new Date();
    const time = `[${now.getHours().toString().padStart(2, '0')}:${now.getMinutes().toString().padStart(2, '0')}:${now.getSeconds().toString().padStart(2, '0')}]`;
    
    const icon = {
        'success': '<i class="fas fa-check-circle" style="color:#00b894;margin-right:5px;"></i>',
        'error': '<i class="fas fa-times-circle" style="color:#d63031;margin-right:5px;"></i>',
        'warning': '<i class="fas fa-exclamation-triangle" style="color:#fdcb6e;margin-right:5px;"></i>',
        'server': '<i class="fas fa-server" style="color:#4a6bff;margin-right:5px;"></i>',
        'connect': '<i class="fas fa-plug" style="color:#00b894;margin-right:5px;"></i>',
        'disconnect': '<i class="fas fa-plug" style="color:#d63031;margin-right:5px;"></i>',
        'multiservice': '<i class="fas fa-cogs" style="color:#6c5ce7;margin-right:5px;"></i>',
        'system': '<i class="fas fa-microchip" style="color:#2d3436;margin-right:5px;"></i>',
        'request': '<i class="fas fa-exchange-alt" style="color:#00cec9;margin-right:5px;"></i>'
    }[type] || '<i class="fas fa-info-circle" style="color:#636e72;margin-right:5px;"></i>';
    
    const entry = document.createElement('div');
    entry.className = 'activity-entry';
    entry.innerHTML = `
        <span class="activity-time">${time}</span>
        ${icon}
        <span class="activity-message">${message}</span>
    `;
    
    elements.activityLog.appendChild(entry);
    elements.activityLog.scrollTop = elements.activityLog.scrollHeight;
    
    // Garder seulement les 50 dernières entrées
    const entries = elements.activityLog.querySelectorAll('.activity-entry');
    if (entries.length > 50) {
        entries[0].remove();
    }
}

// Ajouter un log serveur
function addServerLog(serverId, message) {
    const logContainer = document.getElementById(`${serverId}-log`);
    if (!logContainer) return;
    
    const now = new Date();
    const time = `[${now.getHours().toString().padStart(2, '0')}:${now.getMinutes().toString().padStart(2, '0')}:${now.getSeconds().toString().padStart(2, '0')}]`;
    
    const entry = document.createElement('div');
    entry.className = 'log-entry';
    entry.textContent = `${time} ${message}`;
    
    logContainer.appendChild(entry);
    logContainer.scrollTop = logContainer.scrollHeight;
    
    // Garder seulement les 20 dernières entrées
    const entries = logContainer.querySelectorAll('.log-entry');
    if (entries.length > 20) {
        entries[0].remove();
    }
}

// Mettre à jour les statistiques
function updateStats() {
    if (!systemState.flow) return;
    
    const udpRequests = systemState.flow.filter(f => f.type === 'udp').length;
    const tcpRequests = systemState.flow.filter(f => f.type === 'tcp_date').length;
    
    document.getElementById('stats-udp').textContent = udpRequests || 0;
    document.getElementById('stats-tcp').textContent = tcpRequests || 0;
    document.getElementById('stats-clients').textContent = systemState.clients?.active || 0;
    document.getElementById('stats-errors').textContent = 0; // Simplifié pour l'instant
}

// Mettre à jour les statistiques de flow
function updateFlowStats() {
    elements.flowCount.textContent = systemState.flow ? systemState.flow.length : 0;
    updateStats();
}

// Afficher l'indicateur de chargement
function showLoading(serverType) {
    const serverCard = document.getElementById(`server-${serverType}`);
    if (serverCard) {
        const controls = serverCard.querySelector('.server-controls');
        if (controls) {
            controls.style.opacity = '0.5';
            controls.style.pointerEvents = 'none';
        }
    }
}

// Masquer l'indicateur de chargement
function hideLoading(serverType) {
    const serverCard = document.getElementById(`server-${serverType}`);
    if (serverCard) {
        const controls = serverCard.querySelector('.server-controls');
        if (controls) {
            controls.style.opacity = '1';
            controls.style.pointerEvents = 'auto';
        }
    }
}

// Actualiser tout
function refreshAll() {
    addActivityEntry('Actualisation des données...', 'info');
    if (socket) {
        socket.emit('request_update');
    } else {
        loadSystemStatus();
    }
    showMessage('info', 'Actualisation en cours...');
}

// Exporter les fonctions globales
window.startServer = startServer;
window.stopServer = stopServer;
window.startMultiservice = startMultiservice;
window.stopMultiservice = stopMultiservice;
window.stopAllServers = stopAllServers;
window.refreshAll = refreshAll;

// Initialiser au chargement
document.addEventListener('DOMContentLoaded', init);