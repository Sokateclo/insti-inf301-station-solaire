from datetime import datetime, timezone
import csv
import io
import os
import sqlite3
import time
from flask import Flask, jsonify, request, Response, send_from_directory
from flask_cors import CORS

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
FRONTEND_DIR = os.path.abspath(os.path.join(BASE_DIR, "..", "frontend"))
DB_PATH = os.environ.get("DATABASE_PATH", os.path.join(BASE_DIR, "station_solaire.db"))
OFFLINE_TIMEOUT_SEC = int(os.environ.get("OFFLINE_TIMEOUT_SEC", "15"))
API_KEY = os.environ.get("API_KEY", "").strip()

app = Flask(__name__, static_folder=None)
app.json.compact = True
CORS(app)

etat_commande = {
    "relais_actif": False,
    "last_seen": 0.0
}

def get_db():
    conn = sqlite3.connect(DB_PATH, timeout=10.0)
    conn.row_factory = sqlite3.Row
    conn.execute("PRAGMA journal_mode=WAL;")
    return conn

def init_db():
    db_dir = os.path.dirname(DB_PATH)
    if db_dir:
        os.makedirs(db_dir, exist_ok=True)
    with get_db() as conn:
        conn.execute("""
            CREATE TABLE IF NOT EXISTS mesures (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                tension REAL NOT NULL,
                pourcentage INTEGER NOT NULL,
                temperature REAL NOT NULL,
                etat_batterie TEXT NOT NULL,
                relais_actif INTEGER NOT NULL,
                verrouille INTEGER NOT NULL,
                timestamp TEXT NOT NULL
            )
        """)

init_db()

def verifier_api_key():
    if not API_KEY:
        return None
    fournie = request.headers.get("X-API-Key", "").strip()
    if fournie != API_KEY:
        return jsonify({"status": "unauthorized", "message": "Cle API invalide ou manquante"}), 401
    return None

def calculer_pourcentage(tension: float) -> int:
    pct = round(((tension - 11.50) / (12.80 - 11.50)) * 100)
    return max(0, min(100, pct))

def determiner_etat(tension: float, verrouille: bool) -> str:
    if verrouille or tension <= 11.50:
        return "CRITIQUE"
    if tension >= 13.20:
        return "CHARGE_SOLAIRE"
    return "NORMAL"

@app.route("/api/mesures", methods=["POST"])
def recevoir_mesures():
    auth_err = verifier_api_key()
    if auth_err:
        return auth_err

    data = request.get_json(force=True)
    tension = float(data.get("tension", 0.0))
    temperature = float(data.get("temperature", 0.0))
    relais_esp = bool(data.get("relais_actif", False))
    verrouille = bool(data.get("verrouille", False))

    if verrouille or tension <= 11.50:
        etat_commande["relais_actif"] = False

    pourcentage = calculer_pourcentage(tension)
    etat_bat = determiner_etat(tension, verrouille)
    ts = datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
    etat_commande["last_seen"] = time.time()

    with get_db() as conn:
        conn.execute(
            """INSERT INTO mesures
               (tension, pourcentage, temperature, etat_batterie, relais_actif, verrouille, timestamp)
               VALUES (?, ?, ?, ?, ?, ?, ?)""",
            (tension, pourcentage, temperature, etat_bat, int(relais_esp), int(verrouille), ts)
        )

    return jsonify({
        "status": "ok",
        "commande_relais": etat_commande["relais_actif"],
        "verrouille": verrouille
    })

@app.route("/api/etat", methods=["GET"])
def lire_etat():
    en_ligne = (time.time() - etat_commande["last_seen"]) <= OFFLINE_TIMEOUT_SEC
    with get_db() as conn:
        row = conn.execute("SELECT * FROM mesures ORDER BY id DESC LIMIT 1").fetchone()

    if not row:
        return jsonify({
            "tension": None,
            "pourcentage": 0,
            "temperature": None,
            "etat_batterie": "HORS_LIGNE",
            "charge_solaire": False,
            "relais_actif": False,
            "verrouille": False,
            "delestage_verrouille": False,
            "esp32_en_ligne": False,
            "timestamp": None
        })

    est_verrouille = bool(row["verrouille"]) or float(row["tension"]) <= 11.50
    return jsonify({
        "tension": row["tension"],
        "pourcentage": row["pourcentage"],
        "temperature": row["temperature"],
        "etat_batterie": row["etat_batterie"] if en_ligne else "HORS_LIGNE",
        "charge_solaire": (row["etat_batterie"] == "CHARGE_SOLAIRE") and en_ligne,
        "relais_actif": bool(row["relais_actif"]) if en_ligne else False,
        "verrouille": est_verrouille,
        "delestage_verrouille": est_verrouille,
        "esp32_en_ligne": en_ligne,
        "timestamp": row["timestamp"]
    })

@app.route("/api/commande", methods=["POST"])
def envoyer_commande():
    auth_err = verifier_api_key()
    if auth_err:
        return auth_err

    data = request.get_json(force=True)
    souhait_allumage = bool(data.get("relais_actif", False))

    with get_db() as conn:
        row = conn.execute("SELECT tension, verrouille FROM mesures ORDER BY id DESC LIMIT 1").fetchone()

    if row and (bool(row["verrouille"]) or float(row["tension"]) <= 11.50) and souhait_allumage:
        return jsonify({
            "status": "refuse",
            "message": "Allumage bloqué : rechargez jusqu'à 12,40 V",
            "relais_actif": False
        }), 403

    etat_commande["relais_actif"] = souhait_allumage
    return jsonify({
        "status": "ok",
        "relais_actif": etat_commande["relais_actif"]
    })

@app.route("/api/historique", methods=["GET"])
def lire_historique():
    with get_db() as conn:
        rows = conn.execute(
            "SELECT tension, temperature, timestamp FROM mesures ORDER BY id DESC LIMIT 40"
        ).fetchall()
    return jsonify([dict(r) for r in reversed(rows)])

@app.route("/api/export.csv", methods=["GET"])
def exporter_csv():
    with get_db() as conn:
        rows = conn.execute("SELECT * FROM mesures ORDER BY id DESC LIMIT 500").fetchall()

    output = io.StringIO()
    writer = csv.writer(output, delimiter=";")
    writer.writerow(["Horodatage UTC", "Tension (V)", "Pourcentage (%)", "Temperature (C)", "Etat", "Relais Actif", "Verrouille"])
    for r in rows:
        writer.writerow([r["timestamp"], r["tension"], r["pourcentage"], r["temperature"], r["etat_batterie"], r["relais_actif"], r["verrouille"]])

    return Response(
        output.getvalue(),
        mimetype="text/csv",
        headers={"Content-Disposition": "attachment; filename=historique_station_solaire.csv"}
    )

@app.route("/", methods=["GET"])
def servir_index():
    return send_from_directory(FRONTEND_DIR, "index.html")

@app.route("/<path:chemin>", methods=["GET"])
def servir_statique(chemin: str):
    if chemin == "api" or chemin.startswith("api/"):
        return jsonify({"status": "not_found", "message": "Route API introuvable"}), 404
    cible = os.path.join(FRONTEND_DIR, chemin)
    if os.path.isfile(cible):
        return send_from_directory(FRONTEND_DIR, chemin)
    return jsonify({"status": "not_found", "message": "Ressource introuvable"}), 404

if __name__ == "__main__":
    port = int(os.environ.get("PORT", "8000"))
    debug = os.environ.get("FLASK_DEBUG") == "1"
    app.run(host="0.0.0.0", port=port, debug=debug)
