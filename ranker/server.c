/*
 * User Details Form Server
 * A simple HTTP server written in C (Windows)
 * Serves an HTML form and saves submitted user data to C:\UserData\
 *
 * Compile: gcc server.c -o server.exe -lws2_32
 * Run:     server.exe
 * Open:    http://localhost:8080
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <winsock2.h>
#include <windows.h>
#include <direct.h>

#pragma comment(lib, "ws2_32.lib")

#define PORT        8080
#define BUFFER_SIZE 65536
#define SAVE_DIR    "C:\\UserData"

/* ── URL decode ──────────────────────────────────────────────────── */
static int hex_val(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return 0;
}

static void url_decode(const char *src, char *dst, int dst_len) {
    int i = 0, j = 0;
    while (src[i] && j < dst_len - 1) {
        if (src[i] == '%' && src[i+1] && src[i+2]) {
            dst[j++] = (char)(hex_val(src[i+1]) * 16 + hex_val(src[i+2]));
            i += 3;
        } else if (src[i] == '+') {
            dst[j++] = ' ';
            i++;
        } else {
            dst[j++] = src[i++];
        }
    }
    dst[j] = '\0';
}

/* ── Extract field from POST body ────────────────────────────────── */
static void get_field(const char *body, const char *key, char *out, int out_len) {
    char search[64];
    snprintf(search, sizeof(search), "%s=", key);
    const char *p = strstr(body, search);
    if (!p) { out[0] = '\0'; return; }
    p += strlen(search);
    char raw[1024] = {0};
    int i = 0;
    while (*p && *p != '&' && i < (int)sizeof(raw) - 1)
        raw[i++] = *p++;
    raw[i] = '\0';
    url_decode(raw, out, out_len);
}

/* ── Save user data to file ──────────────────────────────────────── */
static int save_user_data(const char *body) {
    char name[256], email[256], phone[64], age[16], city[128], msg[1024];
    get_field(body, "name",  name,  sizeof(name));
    get_field(body, "email", email, sizeof(email));
    get_field(body, "phone", phone, sizeof(phone));
    get_field(body, "age",   age,   sizeof(age));
    get_field(body, "city",  city,  sizeof(city));
    get_field(body, "msg",   msg,   sizeof(msg));

    /* Create directory if it doesn't exist */
    _mkdir(SAVE_DIR);

    /* Build unique filename: UserData_<timestamp>.txt */
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char filepath[512];
    snprintf(filepath, sizeof(filepath),
             "%s\\UserData_%04d%02d%02d_%02d%02d%02d.txt",
             SAVE_DIR,
             t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
             t->tm_hour, t->tm_min, t->tm_sec);

    FILE *f = fopen(filepath, "w");
    if (!f) return 0;

    fprintf(f, "===========================================\n");
    fprintf(f, "  USER DETAILS SUBMISSION\n");
    fprintf(f, "===========================================\n");
    fprintf(f, "Saved On : %04d-%02d-%02d %02d:%02d:%02d\n\n",
            t->tm_year+1900, t->tm_mon+1, t->tm_mday,
            t->tm_hour, t->tm_min, t->tm_sec);
    fprintf(f, "Name     : %s\n", name);
    fprintf(f, "Email    : %s\n", email);
    fprintf(f, "Phone    : %s\n", phone);
    fprintf(f, "Age      : %s\n", age);
    fprintf(f, "City     : %s\n", city);
    fprintf(f, "Message  : %s\n", msg);
    fprintf(f, "===========================================\n");
    fclose(f);

    printf("[SAVED] %s\n", filepath);
    return 1;
}

/* ── HTML Pages ──────────────────────────────────────────────────── */
static const char *HTML_FORM =
"HTTP/1.1 200 OK\r\n"
"Content-Type: text/html; charset=UTF-8\r\n"
"Connection: close\r\n\r\n"
"<!DOCTYPE html><html lang='en'><head><meta charset='UTF-8'>"
"<meta name='viewport' content='width=device-width,initial-scale=1'>"
"<title>User Details Form</title>"
"<style>"
"  @import url('https://fonts.googleapis.com/css2?family=DM+Serif+Display&family=DM+Sans:wght@300;400;500&display=swap');"
"  *{box-sizing:border-box;margin:0;padding:0}"
"  body{min-height:100vh;background:#0d0d0d;display:flex;align-items:center;"
"       justify-content:center;font-family:'DM Sans',sans-serif;padding:2rem;"
"       background-image:radial-gradient(ellipse 80% 60% at 50% -10%,rgba(255,200,80,.12),transparent);}"
"  .card{width:100%;max-width:520px;background:#161616;border:1px solid #2a2a2a;"
"        border-radius:16px;padding:2.5rem;box-shadow:0 40px 80px rgba(0,0,0,.6);}"
"  h1{font-family:'DM Serif Display',serif;font-size:2rem;color:#f5f5f5;"
"     margin-bottom:.4rem;letter-spacing:-.02em;}"
"  .sub{color:#666;font-size:.88rem;margin-bottom:2rem;font-weight:300;}"
"  label{display:block;font-size:.78rem;font-weight:500;color:#888;"
"        letter-spacing:.08em;text-transform:uppercase;margin-bottom:.4rem;}"
"  input,textarea{width:100%;background:#1e1e1e;border:1px solid #2a2a2a;"
"    border-radius:8px;padding:.75rem 1rem;color:#f0f0f0;font-family:inherit;"
"    font-size:.93rem;outline:none;transition:border .2s,box-shadow .2s;"
"    margin-bottom:1.2rem;}"
"  input:focus,textarea:focus{border-color:#f5c542;box-shadow:0 0 0 3px rgba(245,197,66,.12);}"
"  textarea{resize:vertical;min-height:90px;}"
"  .row{display:grid;grid-template-columns:1fr 1fr;gap:1rem;}"
"  button{width:100%;padding:.85rem;background:linear-gradient(135deg,#f5c542,#e8a800);"
"         border:none;border-radius:8px;font-family:inherit;font-size:.95rem;"
"         font-weight:500;color:#0d0d0d;cursor:pointer;margin-top:.5rem;"
"         transition:opacity .2s,transform .15s;letter-spacing:.02em;}"
"  button:hover{opacity:.9;transform:translateY(-1px);}"
"  button:active{transform:translateY(0);}"
"  .footer{text-align:center;margin-top:1.5rem;font-size:.75rem;color:#444;}"
"</style></head><body>"
"<div class='card'>"
"  <h1>User Details</h1>"
"  <p class='sub'>Fill in your information below — saved locally on this machine.</p>"
"  <form method='POST' action='/submit'>"
"    <label>Full Name</label>"
"    <input type='text' name='name' placeholder='Pranav Sharma' required>"
"    <label>Email Address</label>"
"    <input type='email' name='email' placeholder='injoy@gmail.com' required>"
"    <div class='row'>"
"      <div><label>Phone</label><input type='tel' name='phone' placeholder='+977 98XXXXXXXX'></div>"
"      <div><label>Age</label><input type='number' name='age' placeholder='19' min='1' max='120'></div>"
"    </div>"
"    <label>City</label>"
"    <input type='text' name='city' placeholder='New Baneshwor'>"
"    <label>Message (optional)</label>"
"    <textarea name='msg' placeholder='Any additional notes...'></textarea>"
"    <button type='submit'>Submit Details</button>"
"  </form>"
"  <p class='footer'>Data is saved to C:\\UserData\\ on this machine</p>"
"</div></body></html>";

static const char *HTML_SUCCESS =
"HTTP/1.1 200 OK\r\n"
"Content-Type: text/html; charset=UTF-8\r\n"
"Connection: close\r\n\r\n"
"<!DOCTYPE html><html><head><meta charset='UTF-8'>"
"<meta http-equiv='refresh' content='3;url=/'>"
"<title>Saved!</title>"
"<style>"
"  @import url('https://fonts.googleapis.com/css2?family=DM+Serif+Display&family=DM+Sans:wght@300;400&display=swap');"
"  *{box-sizing:border-box;margin:0;padding:0}"
"  body{min-height:100vh;background:#0d0d0d;display:flex;align-items:center;"
"       justify-content:center;font-family:'DM Sans',sans-serif;text-align:center;"
"       background-image:radial-gradient(ellipse 80% 60% at 50% -10%,rgba(80,255,160,.08),transparent);}"
"  .box{padding:3rem;}"
"  .icon{font-size:3.5rem;margin-bottom:1rem;}"
"  h1{font-family:'DM Serif Display',serif;font-size:2rem;color:#f5f5f5;margin-bottom:.6rem;}"
"  p{color:#666;font-size:.9rem;} a{color:#f5c542;text-decoration:none;}"
"</style></head><body>"
"<div class='box'>"
"  <div class='icon'>✅</div>"
"  <h1>Details Saved!</h1>"
"  <p>Your information has been stored in <strong style='color:#f0f0f0'>C:\\UserData\\</strong></p>"
"  <p style='margin-top:.8rem'>Redirecting in 3 seconds… <a href='/'>Go now</a></p>"
"</div></body></html>";

static const char *HTML_ERROR =
"HTTP/1.1 500 Internal Server Error\r\n"
"Content-Type: text/html; charset=UTF-8\r\n"
"Connection: close\r\n\r\n"
"<html><body style='font-family:sans-serif;background:#0d0d0d;color:#f55;text-align:center;padding:4rem'>"
"<h1>&#10060; Failed to save data</h1>"
"<p style='color:#666'>Could not write to C:\\UserData\\. Check folder permissions.</p>"
"<p><a href='/' style='color:#f5c542'>Go Back</a></p>"
"</body></html>";

/* ── Handle one client connection ────────────────────────────────── */
static void handle_client(SOCKET client) {
    char buf[BUFFER_SIZE] = {0};
    int received = recv(client, buf, sizeof(buf) - 1, 0);
    if (received <= 0) { closesocket(client); return; }
    buf[received] = '\0';

    /* Determine method and path */
    int is_post   = (strncmp(buf, "POST", 4) == 0);
    int is_submit = (strstr(buf, "POST /submit") != NULL);

    printf("[REQ] %s\n", is_post ? "POST /submit" : "GET /");

    if (is_submit) {
        /* POST body is after the blank line \r\n\r\n */
        char *body = strstr(buf, "\r\n\r\n");
        if (body) body += 4;
        else body = "";

        if (save_user_data(body))
            send(client, HTML_SUCCESS, (int)strlen(HTML_SUCCESS), 0);
        else
            send(client, HTML_ERROR,   (int)strlen(HTML_ERROR),   0);
    } else {
        send(client, HTML_FORM, (int)strlen(HTML_FORM), 0);
    }

    closesocket(client);
}

/* ── Main ────────────────────────────────────────────────────────── */
int main(void) {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "WSAStartup failed\n"); return 1;
    }

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == INVALID_SOCKET) {
        fprintf(stderr, "socket() failed\n"); return 1;
    }

    /* Allow port reuse */
    int opt = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    struct sockaddr_in addr = {0};
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port        = htons(PORT);

    if (bind(server, (struct sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        fprintf(stderr, "bind() failed — is port %d already in use?\n", PORT);
        closesocket(server); WSACleanup(); return 1;
    }
    if (listen(server, 10) == SOCKET_ERROR) {
        fprintf(stderr, "listen() failed\n");
        closesocket(server); WSACleanup(); return 1;
    }

    printf("===========================================\n");
    printf("  User Details Form Server\n");
    printf("===========================================\n");
    printf("  Listening on  : http://localhost:%d\n", PORT);
    printf("  Saving data to: %s\\\n", SAVE_DIR);
    printf("  Press Ctrl+C to stop.\n");
    printf("===========================================\n\n");

    /* Open browser automatically */
    ShellExecuteA(NULL, "open", "http://localhost:8080", NULL, NULL, SW_SHOWNORMAL);

    while (1) {
        struct sockaddr_in client_addr;
        int addr_len = sizeof(client_addr);
        SOCKET client = accept(server, (struct sockaddr*)&client_addr, &addr_len);
        if (client == INVALID_SOCKET) continue;
        handle_client(client);
    }

    closesocket(server);
    WSACleanup();
    return 0;
}
