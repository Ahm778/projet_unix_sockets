#!/usr/bin/env python3
"""
SERVEUR WEB - Version corrigée (sans erreurs de sérialisation)
"""
import json
import random
import os
import subprocess
import threading
from datetime import datetime
from flask import Flask, jsonify, request, send_file
from flask_socketio import SocketIO, emit

app = Flask(__name__, static_folder='.', static_url_path='')
app.config['SECRET_KEY'] = 'multiservice_project'
socketio = SocketIO(app, cors_allowed_origins="*")

# ==================== CONFIGURATION ====================

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_ROOT = os.path.dirname(BASE_DIR)

print(f"Base dir: {BASE_DIR}")
print(f"Project root: {PROJECT_ROOT}")

# Chemins aux exécutables
EXECUTABLES = {
    'udp': {
        'paths': [
            os.path.join(PROJECT_ROOT, 'Partie1_UDP', 'monServeurUDP.exe'),
            os.path.join(PROJECT_ROOT, 'Partie1_UDP', 'monServeurUDP')
        ],
        'port': 9090,
        'args': ['127.0.0.1', '9090']
    },
    'tcp_date': {
        'paths': [
            os.path.join(PROJECT_ROOT, 'Partie2_TCP', 'Etape1_Moniteur', 'monServeurTCP.exe'),
            os.path.join(PROJECT_ROOT, 'Partie2_TCP', 'Etape1_Moniteur', 'monServeurTCP'),
            os.path.join(PROJECT_ROOT, 'Partie2_TCP', 'Etape1_Moniteur', 'serveur_tcp.exe')
        ],
        'port': 8080,
        'args': ['127.0.0.1', '8080']
    },
    'multiservice_proxy': {
        'paths': [
            os.path.join(PROJECT_ROOT, 'Partie2_TCP', 'Etape3_Multiservice', 'serveur_principal.exe'),
            os.path.join(PROJECT_ROOT, 'Partie2_TCP', 'Etape3_Multiservice', 'serveur_principal')
        ],
        'port': 8080,
        'args': ['127.0.0.1', '8080']
    },
    'multiservice_date': {
        'paths': [
            os.path.join(PROJECT_ROOT, 'Partie2_TCP', 'Etape3_Multiservice', 'service_date.exe'),
            os.path.join(PROJECT_ROOT, 'Partie2_TCP', 'Etape3_Multiservice', 'service_date')
        ],
        'port': 8081,
        'args': []
    },
    'multiservice_files': {
        'paths': [
            os.path.join(PROJECT_ROOT, 'Partie2_TCP', 'Etape3_Multiservice', 'service_fichiers.exe'),
            os.path.join(PROJECT_ROOT, 'Partie2_TCP', 'Etape3_Multiservice', 'service_fichiers')
        ],
        'port': 8082,
        'args': []
    },
    'multiservice_content': {
        'paths': [
            os.path.join(PROJECT_ROOT, 'Partie2_TCP', 'Etape3_Multiservice', 'service_contenu.exe'),
            os.path.join(PROJECT_ROOT, 'Partie2_TCP', 'Etape3_Multiservice', 'service_contenu')
        ],
        'port': 8083,
        'args': []
    },
    'multiservice_stats': {
        'paths': [
            os.path.join(PROJECT_ROOT, 'Partie2_TCP', 'Etape3_Multiservice', 'service_stats.exe'),
            os.path.join(PROJECT_ROOT, 'Partie2_TCP', 'Etape3_Multiservice', 'service_stats')
        ],
        'port': 8084,
        'args': []
    }
}

# ==================== ÉTAT DU SYSTÈME ====================

# État qui peut être sérialisé en JSON
system_state = {
    'servers': {},
    'clients': {'active': 0, 'total': 0},
    'flow': [],
    'start_time': datetime.now().isoformat(),
    'available_servers': []
}

# Stockage séparé des processus (non sérialisé)
processes = {}

# Vérifier les exécutables
for server_id, info in EXECUTABLES.items():
    found_path = None
    for path in info['paths']:
        if os.path.exists(path):
            found_path = path
            break
    
    system_state['servers'][server_id] = {
        'port': info['port'],
        'status': 'stopped',
        'available': found_path is not None,
        'path': found_path,
        'pid': None
    }
    
    if found_path:
        system_state['available_servers'].append(server_id)
        print(f"✓ {server_id}: {found_path}")
    else:
        print(f"✗ {server_id}: NON TROUVÉ")

# ==================== FONCTIONS DE GESTION ====================

def log_activity(message, category='info'):
    """Enregistrer une activité"""
    entry = {
        'type': category,
        'message': message,
        'timestamp': datetime.now().isoformat()
    }
    system_state['flow'].append(entry)
    
    # Émettre via socket
    try:
        socketio.emit('flow_update', entry)
    except:
        pass
    
    # Garder max 100 entrées
    if len(system_state['flow']) > 100:
        system_state['flow'] = system_state['flow'][-100:]
    
    print(f"[{category.upper()}] {message}")

def get_serializable_state():
    """Retourne un état sérialisable (sans objets Popen)"""
    serializable_state = {
        'servers': {},
        'clients': system_state['clients'].copy(),
        'flow': system_state['flow'].copy(),
        'start_time': system_state['start_time'],
        'available_servers': system_state['available_servers'].copy()
    }
    
    # Copier les serveurs sans processus
    for server_id, server_info in system_state['servers'].items():
        serializable_state['servers'][server_id] = {
            'port': server_info['port'],
            'status': server_info['status'],
            'available': server_info['available'],
            'path': server_info['path'],
            'pid': server_info['pid']
        }
    
    return serializable_state

def emit_system_update():
    """Envoyer la mise à jour du système"""
    try:
        socketio.emit('system_update', get_serializable_state())
    except Exception as e:
        print(f"Erreur d'émission: {e}")

def start_real_server(server_id):
    """Démarrer un vrai serveur C"""
    if server_id not in system_state['servers']:
        return False, "Serveur inconnu"
    
    server = system_state['servers'][server_id]
    
    if not server['available']:
        return False, "Exécutable non trouvé"
    
    if server['status'] == 'running':
        return False, "Serveur déjà en cours d'exécution"
    
    try:
        # Construire la commande
        cmd = [server['path']] + EXECUTABLES[server_id]['args']
        
        # Démarrer le processus
        process = subprocess.Popen(
            cmd,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            bufsize=1,
            universal_newlines=True,
            creationflags=subprocess.CREATE_NO_WINDOW if os.name == 'nt' else 0
        )
        
        # Stocker le processus
        processes[server_id] = process
        server['status'] = 'running'
        server['pid'] = process.pid
        
        # Thread pour lire la sortie
        threading.Thread(
            target=read_server_output,
            args=(server_id, process),
            daemon=True
        ).start()
        
        log_activity(f"Serveur {server_id} démarré (PID: {process.pid})", 'server_start')
        emit_system_update()
        
        return True, f"Serveur {server_id} démarré sur le port {server['port']}"
        
    except Exception as e:
        return False, f"Erreur: {str(e)}"

def stop_real_server(server_id):
    """Arrêter un vrai serveur C"""
    if server_id not in system_state['servers']:
        return False, "Serveur inconnu"
    
    server = system_state['servers'][server_id]
    
    if server['status'] != 'running':
        return False, "Serveur non en cours d'exécution"
    
    try:
        if server_id in processes:
            process = processes[server_id]
            process.terminate()
            try:
                process.wait(timeout=5)
            except subprocess.TimeoutExpired:
                process.kill()
            
            del processes[server_id]
        
        server['status'] = 'stopped'
        server['pid'] = None
        
        log_activity(f"Serveur {server_id} arrêté", 'server_stop')
        emit_system_update()
        
        return True, f"Serveur {server_id} arrêté"
        
    except Exception as e:
        return False, f"Erreur: {str(e)}"

def read_server_output(server_id, process):
    """Lire la sortie d'un serveur"""
    try:
        for line in iter(process.stdout.readline, ''):
            if line:
                line = line.strip()
                if line:
                    # Émettre le log
                    try:
                        socketio.emit('server_log', {
                            'server': server_id,
                            'message': line,
                            'timestamp': datetime.now().isoformat()
                        })
                    except:
                        pass
        
        # Quand le processus se termine
        process.wait()
        
        if server_id in system_state['servers']:
            system_state['servers'][server_id]['status'] = 'stopped'
            system_state['servers'][server_id]['pid'] = None
            if server_id in processes:
                del processes[server_id]
            
            log_activity(f"Serveur {server_id} s'est arrêté", 'server_stop')
            emit_system_update()
            
    except Exception as e:
        print(f"Erreur lecture sortie {server_id}: {e}")

# ==================== ROUTES API ====================

@app.route('/')
def index():
    return send_file('index.html')

@app.route('/api/status')
def api_status():
    return jsonify(get_serializable_state())

@app.route('/api/start/<server_id>')
def api_start_server(server_id):
    success, message = start_real_server(server_id)
    return jsonify({'success': success, 'message': message})

@app.route('/api/stop/<server_id>')
def api_stop_server(server_id):
    success, message = stop_real_server(server_id)
    return jsonify({'success': success, 'message': message})

@app.route('/api/udp/send')
def api_udp_send():
    """Simuler une requête UDP"""
    n = request.args.get('n', 10, type=int)
    
    if n < 1 or n > 100:
        return jsonify({'success': False, 'error': 'n doit être entre 1 et 100'})
    
    # Simuler la réponse
    numbers = [random.randint(1, 100) for _ in range(min(n, 100))]
    
    log_activity(f"Requête UDP: n={n} → {len(numbers)} nombres", 'udp')
    
    return jsonify({
        'success': True,
        'request': n,
        'response': numbers,
        'count': len(numbers),
        'timestamp': datetime.now().isoformat()
    })

@app.route('/api/tcp/date')
def api_tcp_date():
    """Simuler une requête TCP date"""
    now = datetime.now()
    
    log_activity(f"Requête TCP Date: {now.strftime('%H:%M:%S')}", 'tcp_date')
    
    return jsonify({
        'success': True,
        'date': now.strftime('%A %d %B %Y'),
        'time': now.strftime('%H:%M:%S'),
        'timestamp': now.isoformat()
    })

@app.route('/api/multiservice/auth', methods=['POST'])
def api_multiservice_auth():
    """Authentification simulée"""
    try:
        data = request.json
        username = data.get('username', '')
        password = data.get('password', '')
        
        # Utilisateurs de test
        valid_users = {
            'user1': 'pass1',
            'admin': 'admin123',
            'test': 'test'
        }
        
        if username in valid_users and valid_users[username] == password:
            log_activity(f"Authentification réussie: {username}", 'auth')
            return jsonify({
                'success': True,
                'message': 'Authentification réussie',
                'username': username
            })
        else:
            log_activity(f"Échec authentification: {username}", 'auth')
            return jsonify({
                'success': False,
                'error': 'Identifiants incorrects'
            })
            
    except Exception as e:
        return jsonify({'success': False, 'error': str(e)})

# ==================== WEB SOCKETS ====================

@socketio.on('connect')
def handle_connect():
    emit('system_update', get_serializable_state())
    emit('flow_history', system_state['flow'][-50:])

@socketio.on('request_update')
def handle_request_update():
    emit('system_update', get_serializable_state())

# ==================== MAIN ====================

if __name__ == '__main__':
    print("=" * 60)
    print("🌐 INTERFACE WEB - VERSION CORRIGÉE")
    print("=" * 60)
    print("Serveurs détectés:")
    for server_id in system_state['available_servers']:
        port = system_state['servers'][server_id]['port']
        print(f"  ✓ {server_id}: port {port}")
    print("=" * 60)
    print("URLs disponibles:")
    print(f"  • Dashboard:        http://localhost:5000")
    print(f"  • Client UDP:       http://localhost:5000/clients/udp_client.html")
    print(f"  • Client TCP:       http://localhost:5000/clients/tcp_client.html")
    print(f"  • Client Multiserv: http://localhost:5000/clients/multiservice_client.html")
    print("=" * 60)
    
    try:
        socketio.run(app, host='0.0.0.0', port=5000, debug=False, use_reloader=False)
    except KeyboardInterrupt:
        print("\nArrêt du serveur...")
        # Arrêter tous les processus
        for server_id in list(processes.keys()):
            try:
                processes[server_id].terminate()
            except:
                pass