#pragma once
#include <Arduino.h>

const char setupPage[] PROGMEM = R"longText(<!doctype html>
<html lang="en">
  <head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width,initial-scale=1">
    <title>Botclock Setup</title>
    <style>
      * {
        box-sizing: border-box
      }

      body {
        margin: 0;
        background: #faf8f5;
        color: #242220;
        font: 16px/1.45 system-ui, sans-serif
      }

      main {
        width: min(100%, 460px);
        margin: auto;
        padding: clamp(28px, 9vh, 96px) 24px 20px
      }

      header {
        text-align: center
      }

      .brand {
        display: flex;
        align-items: center;
        justify-content: center;
        gap: 10px;
        color: #ed591c;
        font-size: 22px;
        letter-spacing: 2px;
        font-weight: 800
      }

      h1 {
        font-size: clamp(23px, 6.6vw, 29px);
        letter-spacing: -.04em;
        line-height: 1.2;
        margin: 26px 0 8px
      }

      p {
        margin: 0;
        color: #706962
      }

      form {
        margin-top: 34px
      }

      label {
        display: block;
        font-weight: 600;
        font-size: 14px;
        margin: 20px 0 7px
      }

      .field {
        display: flex;
        align-items: center;
        border: 1px solid #cec8c1;
        background: white;
        border-radius: 12px;
        color: #786f68;
        padding-left: 15px
      }

      .field:focus-within {
        border-color: #e85a1c;
        box-shadow: 0 0 0 3px #ffddc9
      }

      svg {
        flex: none;
        display: block
      }

      input,
      button {
        font: inherit;
        border: 0;
        background: none;
        color: inherit
      }

      input {
        min-width: 0;
        width: 100%;
        padding: 0 12px;
        height: 52px;
        color: #242220;
        outline: none
      }

      input::placeholder {
        color: #837c76
      }

      input::-ms-reveal {
        display: none
      }

      button {
        cursor: pointer
      }

      button:focus-visible,
      a:focus-visible {
        outline: 3px solid #84350a;
        outline-offset: 3px
      }

      #eye {
        padding: 14px;
        border-radius: 9px
      }

      #eye:hover {
        color: #282420
      }

      #eye[aria-pressed=false] path:last-child {
        display: none
      }

      .connect {
        display: flex;
        align-items: center;
        justify-content: center;
        gap: 10px;
        margin-top: 26px;
        border-radius: 12px;
        background: #ce4509;
        color: white;
        font-weight: 650;
        width: 100%;
        min-height: 52px;
        box-shadow: 0 3px 6px #a638091a
      }

      .connect:hover {
        background: #bc3b04
      }

      .connect:active {
        transform: translateY(1px)
      }

      footer {
        display: flex;
        align-items: center;
        justify-content: space-between;
        gap: 8px;
        flex-wrap: wrap;
        border-top: 1px solid #e2dcd5;
        margin-top: 36px;
        padding-top: 12px;
        font-size: 13px
      }

      a {
        color: #9d3709;
        font-weight: 600;
        padding: 10px 0;
        text-underline-offset: 3px
      }

      @media(min-width:560px) {
        main {
          margin: 8vh auto;
          padding: 42px 36px 22px;
          border-radius: 24px;
          background: #fffcf9;
          border: 1px solid #e9e2da;
          box-shadow: 0 16px 48px #4423060a
        }
      }

      @media(max-height:560px) {
        main {
          padding-top: 16px;
          margin-top: 0
        }

        form,
        footer,
        h1 {
          margin-top: 16px
        }

        label {
          margin-top: 12px
        }
      }
    </style>
  </head>
  <body>
    <main>
      <header>
        <div class="brand">
          <svg aria-hidden="true" width="40" height="36" viewBox="0 0 40 36" fill="currentColor">
            <path d="M18 4h4v7h-4zM0 16h5v9H0zm35 0h5v9h-5z" />
            <circle cx="20" cy="4" r="3.5" />
            <rect x="4" y="9" width="32" height="24" rx="8" />
            <rect x="9" y="14" width="22" height="13" rx="5" fill="white" />
            <path d="M14 18h3v5h-3zm9 0h3v5h-3z" />
          </svg>BOTCLOCK
        </div>
        <h1>Welcome to Botclock</h1>
        <p>Let's get your clock connected.</p>
      </header>
      <form action="/connect" method="POST">
        <label for="ssid">Network name</label>
        <div class="field">
          <svg aria-hidden="true" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round">
            <path d="M2 8a16 16 0 0 1 20 0M5.5 12a10.5 10.5 0 0 1 13 0M9 16a5 5 0 0 1 6 0M12 20h.01" />
          </svg>
          <input id="ssid" name="ssid" placeholder="Your Wi-Fi network" required autocapitalize="none" autocorrect="off" spellcheck="false" autocomplete="off">
        </div>
        <label for="pass">Network password</label>
        <div class="field">
          <svg aria-hidden="true" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8">
            <rect x="4.5" y="10" width="15" height="11" rx="3" />
            <path d="M8 10V7a4 4 0 0 1 8 0v3M12 14v3" />
          </svg>
          <input type="password" id="pass" name="pass" placeholder="Wi-Fi password" autocomplete="off">
          <button id="eye" type="button" hidden aria-controls="pass" aria-label="Show password" aria-pressed="false">
            <svg aria-hidden="true" width="20" height="20" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8">
              <path d="M2 12Q12 -3 22 12Q12 27 2 12Z" />
              <circle cx="12" cy="12" r="3" />
              <path d="M3 3l18 18" />
            </svg>
          </button>
        </div>
        <button class="connect" type="submit">Connect<svg aria-hidden="true" width="19" height="19" viewBox="0 0 24 24" stroke="currentColor" stroke-width="2" fill="none" stroke-linecap="round" stroke-linejoin="round">
            <path d="M4 12h16m-6-6 6 6-6 6" />
          </svg></button>
        <p id="connectionStatus" role="status"></p>
      </form>
      <footer>
        <p>&copy; 2026 Archie McLellan</p><a href="/about">About</a>
      </footer>
    </main>
    <script>
      const connectButton = document.querySelector(".connect");
      const form = document.querySelector("form");
      const statusText = document.getElementById("connectionStatus");
      const eye = document.getElementById('eye'),
        pw = document.getElementById('pass');
      eye.hidden = false;
      eye.onclick = () => {
        const show = pw.type === 'password';
        pw.type = show ? 'text' : 'password';
        eye.setAttribute('aria-pressed', String(show));
      };

      form.addEventListener("submit", async function(event) {
        event.preventDefault();
        statusText.textContent = "Connecting...";
        connectButton.disabled = true;

        const formData = new FormData(form);
        try {
          const response = await fetch("/connect", {
            method: "POST",
            body: new URLSearchParams(formData)
          });

          if (!response.ok) {
            const message = await response.text();

            statusText.textContent = message;
            connectButton.disabled = false;

            return;
          }
        } catch (e){
          statusText.textContent = "Could not reach BotClock";
          connectButton.disabled = false;
          return;
        }

        checkStatus();
      });

      async function checkStatus() {
        try {
          const response = await fetch("/status");

          if (!response.ok) {
            throw new Error("HTTP error");
          }

          const data = await response.json();

          if(data.status === "connected"){
            statusText.textContent = "Connected";
          } else if (data.status === "connecting"){
            setTimeout(checkStatus, 1000);
          } else if (data.status === "failed"){
            statusText.textContent  = "Failed";
            connectButton.disabled = false;
          } else if (data.status === "idle"){
            statusText.textContent  = "";
            connectButton.disabled = false;
          } else {
            statusText.textContent = "Unexpected status";
            connectButton.disabled = false;
          }

        } catch (error) {
          statusText.textContent = "Could not reach BotClock";
          connectButton.disabled = false;
        }
      }
    </script>
  </body>
</html>)longText";
