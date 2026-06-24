import telebot
import sqlite3
from datetime import datetime, timedelta
import cv2
import numpy as np
import threading
import time
import os
from dotenv import load_dotenv

load_dotenv()
BOT_TOKEN = os.getenv("BOT_TOKEN")
ADMIN_ID = 1203509016

DB_PATH = '/Users/uzer/Fi_Tutan/build/Qt_6_11_0_for_macOS-Debug/Tutan.db'

bot = telebot.TeleBot(BOT_TOKEN)


def init_bot_db():
    try:
        conn = sqlite3.connect(DB_PATH)
        cursor = conn.cursor()
        cursor.execute("ALTER TABLE Clients ADD COLUMN telegram_id TEXT")
        conn.commit()
    except sqlite3.OperationalError:
        pass
    finally:
        conn.close()


init_bot_db()



# ПРОФЕСІЙНИЙ ФІЛЬТР ЗАГОСТРЕННЯ І КОРЕКЦІЇ QR-МАТРИЦЬ
def decode_qr_smart(img):
    detector = cv2.QRCodeDetector()

    # Спроба 1: Оригінал
    qr_data, _, _ = detector.detectAndDecode(img)
    if qr_data: return qr_data

    # Спроба 2: Конвертація у сірий колір
    gray = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY)
    qr_data, _, _ = detector.detectAndDecode(gray)
    if qr_data: return qr_data

    # Спроба 3: Цифрове загострення
    kernel = np.array([[0, -1, 0], [-1, 5, -1], [0, -1, 0]])
    sharpened = cv2.filter2D(gray, -1, kernel)
    qr_data, _, _ = detector.detectAndDecode(sharpened)
    if qr_data: return qr_data

    # Спроба 4: Робота з інверсією
    inverted = cv2.bitwise_not(gray)
    qr_data, _, _ = detector.detectAndDecode(inverted)
    if qr_data: return qr_data

    # Спроба 5: Адаптивний блоковий поріг
    thresh = cv2.adaptiveThreshold(gray, 255, cv2.ADAPTIVE_THRESH_GAUSSIAN_C, cv2.THRESH_BINARY, 51, 11)
    qr_data, _, _ = detector.detectAndDecode(thresh)
    if qr_data: return qr_data

    # Спроба 6: Подвійний масштаб + легке розмиття муару
    resized = cv2.resize(gray, (0, 0), fx=2, fy=2, interpolation=cv2.INTER_CUBIC)
    blurred = cv2.GaussianBlur(resized, (3, 3), 0)
    qr_data, _, _ = detector.detectAndDecode(blurred)
    if qr_data: return qr_data

    return None


# КОРЕКТНА ЛОГІКА ПЕРЕВІРКИ СТАТУСІВ
def process_visit(login, message):
    try:
        conn = sqlite3.connect(DB_PATH)
        cursor = conn.cursor()

        cursor.execute(
            "SELECT ID_CLIENT, full_name, client_type, status, expiry_date, visits_left FROM Clients WHERE user_login = ?",
            (login,))
        client = cursor.fetchone()

        if not client:
            bot.reply_to(message, f"❌ Клієнта з логіном {login} не знайдено в базі даних.")
            return

        client_id, full_name, c_type, status, expiry_str, visits_left = client
        now_str = datetime.now().strftime("%d.%m.%Y %H:%M:%S")

        # 1. ПЕРЕВІРКА: Заблокований
        if status == "Заблокований":
            cursor.execute("INSERT INTO visits (client_id, visit_datetime) VALUES (?, ?)", (client_id, now_str))
            conn.commit()
            bot.reply_to(message,
                         f"🚫 <b>ВХІД ЗАБОРОНЕНО</b>\n\nКлієнт <b>{full_name}</b> заблокований в системі фітнес-центру!",
                         parse_mode="HTML")
            return

        is_expired = False
        try:
            exp_date = datetime.strptime(expiry_str, "%d.%m.%Y")
            if exp_date < datetime.now():
                is_expired = True
        except Exception:
            if "Протерміновано" in c_type: is_expired = True

        if "Протерміновано" in c_type: is_expired = True

        # 2. ПЕРЕВІРКА: Протерміновано по даті
        if is_expired:
            cursor.execute(
                "UPDATE Clients SET visits_left = 0, client_type = 'Протерміновано (Час)', status = 'Неактивний' WHERE ID_CLIENT = ?",
                (client_id,))
            cursor.execute("INSERT INTO visits (client_id, visit_datetime) VALUES (?, ?)", (client_id, now_str))
            conn.commit()
            bot.reply_to(message,
                         f"❌ <b>ВХІД ЗАБОРОНЕНО (ПРОТЕРМІНОВАНО)</b>\n\nКлієнт: <b>{full_name}</b>\n\nАбонемент прострочено. Заняття анульовано (0), статус переведено в <b>Неактивний</b>.",
                         parse_mode="HTML")
            return

        # 3. ПЕРЕВІРКА: Обнулено адміном вручну
        if "Обнулено" in c_type:
            cursor.execute("UPDATE Clients SET visits_left = 0, status = 'Неактивний' WHERE ID_CLIENT = ?",
                           (client_id,))
            cursor.execute("INSERT INTO visits (client_id, visit_datetime) VALUES (?, ?)", (client_id, now_str))
            conn.commit()
            bot.reply_to(message,
                         f"❌ <b>ВХІД ЗАБОРОНЕНО (АНУЛЬОВАНО)</b>\n\nКлієнт: <b>{full_name}</b>\n\nАбонемент було примусово обнулено адміністрацією.",
                         parse_mode="HTML")
            return

        # 4. ПЕРЕВІРКА: Закінчилися візити
        if visits_left <= 0:
            cursor.execute(
                "UPDATE Clients SET client_type = 'Обнулено (Вичерпано ліміт)', status = 'Неактивний' WHERE ID_CLIENT = ?",
                (client_id,))
            cursor.execute("INSERT INTO visits (client_id, visit_datetime) VALUES (?, ?)", (client_id, now_str))
            conn.commit()
            bot.reply_to(message,
                         f"❌ <b>ВХІД ЗАБОРОНЕНО</b>\n\nКлієнт: <b>{full_name}</b>\n\nНа рахунку немає доступних занять (0).",
                         parse_mode="HTML")
            return

        # 5. ФІКСАЦІЯ УСПІШНОГО ВІЗИТУ
        visits_left -= 1
        cursor.execute("UPDATE Clients SET visits_left = ? WHERE ID_CLIENT = ?", (visits_left, client_id))
        cursor.execute("INSERT INTO visits (client_id, visit_datetime) VALUES (?, ?)", (client_id, now_str))

        response_msg = f"✅ <b>ВІЗИТ ВІДМІЧЕНО!</b>\n\nКлієнт: <b>{full_name}</b>\nТариф: {c_type}\nЗалишок занять: <b>{visits_left}</b>"

        if visits_left == 0:
            cursor.execute(
                "UPDATE Clients SET client_type = 'Обнулено (Ліміт)', status = 'Неактивний' WHERE ID_CLIENT = ?",
                (client_id,))

        conn.commit()
        bot.reply_to(message, response_msg, parse_mode="HTML")

    except Exception as e:
        bot.reply_to(message, f"⚠️ Помилка бази даних: {e}")
    finally:
        if conn: conn.close()


# ОБРОБНИКИ КОМАНД ТЕЛЕГРАМ
@bot.message_handler(commands=['start'])
def send_welcome(message):
    if message.chat.id == ADMIN_ID:
        bot.reply_to(message,
                     "⚙️ <b>Панель адміністратора Fi_Tutan</b>\n\nНадсилай фото QR-коду перепустки для реєстрації відвідування або введи логін вручну (наприклад: <code>FITUTAN_Lox</code>).",
                     parse_mode="HTML")
    else:
        bot.reply_to(message,
                     "👋 <b>Вітаємо у фітнес-центрі «Титан»!</b>\n\nЩоб підв'язати свій акаунт та отримувати push-сповіщення, введи команду:\n<code>/link твій_логін</code>",
                     parse_mode="HTML")


@bot.message_handler(commands=['link'])
def link_client_account(message):
    args = message.text.split()
    if len(args) < 2:
        bot.reply_to(message, "⚠️ Будь ласка, вкажи свій логін після команди. Наприклад: <code>/link ivan2026</code>",
                     parse_mode="HTML")
        return

    login = args[1].strip()
    try:
        conn = sqlite3.connect(DB_PATH)
        cursor = conn.cursor()
        cursor.execute("SELECT full_name FROM Clients WHERE user_login = ?", (login,))
        row = cursor.fetchone()

        if row:
            cursor.execute("UPDATE Clients SET telegram_id = ? WHERE user_login = ?", (str(message.chat.id), login))
            conn.commit()
            bot.reply_to(message, f"🎯 <b>Акаунт успішно підв'язано!</b>\nКлієнт: {row[0]}", parse_mode="HTML")
        else:
            bot.reply_to(message, f"❌ Користувача з логіном '{login}' не знайдено.")
    except Exception as e:
        bot.reply_to(message, f"Помилка: {e}")
    finally:
        if conn: conn.close()


@bot.message_handler(func=lambda message: message.text and message.text.startswith('FITUTAN_'))
def handle_text_qr(message):
    if message.chat.id != ADMIN_ID: return
    login = message.text.replace('FITUTAN_', '').strip()
    process_visit(login, message)


@bot.message_handler(content_types=['photo'])
def handle_photo_qr(message):
    if message.chat.id != ADMIN_ID: return
    try:
        file_info = bot.get_file(message.photo[-1].file_id)
        downloaded_file = bot.download_file(file_info.file_path)

        nparr = np.frombuffer(downloaded_file, np.uint8)
        img = cv2.imdecode(nparr, cv2.IMREAD_COLOR)

        qr_data = decode_qr_smart(img)

        if not qr_data:
            bot.reply_to(message,
                         "🤷‍♂️ QR-код не розпізнано. Спробуй зробити фото трохи далі (щоб була біла рамка) або введи логін вручну.")
            return

        if qr_data.startswith('FITUTAN_'):
            login = qr_data.replace('FITUTAN_', '').strip()
            process_visit(login, message)
        else:
            bot.reply_to(message, "⚠️ Виявлено сторонній QR-код.")
    except Exception as e:
        bot.reply_to(message, f"❌ Помилка сканування: {e}")


def check_expiry_scheduler():
    while True:
        try:
            target_date = (datetime.now() + timedelta(days=3)).strftime("%d.%m.%Y")
            conn = sqlite3.connect(DB_PATH)
            cursor = conn.cursor()
            cursor.execute(
                "SELECT telegram_id, full_name, client_type FROM Clients WHERE expiry_date = ? AND telegram_id IS NOT NULL",
                (target_date,))
            users = cursor.fetchall()
            for user in users:
                tg_id, name, c_type = user
                try:
                    bot.send_message(int(tg_id),
                                     f"📋 <b>Нагадування!</b>\n\nШановний {name}, строк дії абонемента «{c_type}» закінчується через 3 дні.")
                except Exception:
                    pass
        except Exception:
            pass
        time.sleep(86400)


scheduler_thread = threading.Thread(target=check_expiry_scheduler, daemon=True)
scheduler_thread.start()

print("🤖 Розумний FiTgBot запущений! Всі логічні бізнес-правила виправлено.")
bot.polling(none_stop=True)