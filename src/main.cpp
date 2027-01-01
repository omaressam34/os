#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>

#include <array>
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#pragma comment(lib, "Ws2_32.lib")

namespace {
constexpr wchar_t kWindowClass[] = L"OSChatSystemsWindow";
constexpr wchar_t kWindowTitle[] = L"OS Chat Systems";
constexpr UINT kChatMessage = WM_APP + 1;
constexpr UINT kStatusMessage = WM_APP + 2;
constexpr int kPort = 5050;
constexpr int kHostEdit = 101;
constexpr int kNameEdit = 102;
constexpr int kTranscript = 103;
constexpr int kMessageEdit = 104;
constexpr int kServerButton = 105;
constexpr int kConnectButton = 106;
constexpr int kSharedButton = 107;
constexpr int kSendButton = 108;
constexpr int kClearButton = 112;
constexpr int kCopyButton = 113;
constexpr int kHelpButton = 114;
constexpr int kHeadingLabel = 115;
constexpr int kSubtitleLabel = 116;
constexpr int kTranscriptLabel = 117;
constexpr int kComposeLabel = 118;
constexpr int kStatusLabel = 119;
constexpr int kDraftCountLabel = 120;
constexpr int kConnectionLabel = 122;
constexpr int kClearDraftButton = 123;
constexpr UINT kSetCueBanner = 0x1501;
constexpr int kNameLabel = 109;
constexpr int kHostLabel = 110;
constexpr int kPortLabel = 111;
constexpr LONG kSharedMagic = 0x4F534332; // OSC2
constexpr std::size_t kMessageCapacity = 64;
constexpr std::size_t kMaxWireMessageBytes = 4096;

struct SharedMessage {
    wchar_t sender[32];
    wchar_t text[1024];
};

struct SharedRoom {
    LONG magic;
    LONG64 sequence;
    SharedMessage messages[kMessageCapacity];
};

constexpr int kPageMargin = 18;
constexpr int kControlGap = 8;
constexpr int kSectionGap = 12;
constexpr int kInputHeight = 36;
constexpr COLORREF kCanvasColor = RGB(24, 30, 40);
constexpr COLORREF kFieldColor = RGB(35, 43, 56);
constexpr COLORREF kTextColor = RGB(232, 238, 247);
constexpr COLORREF kSuccessColor = RGB(121, 213, 173);
constexpr COLORREF kWarningColor = RGB(250, 190, 119);
constexpr COLORREF kMutedColor = RGB(164, 180, 200);
constexpr COLORREF kButtonColor = RGB(43, 55, 72);
constexpr COLORREF kButtonBorder = RGB(66, 83, 105);
constexpr COLORREF kPrimaryColor = RGB(94, 190, 245);
constexpr COLORREF kPressedColor = RGB(48, 69, 91);
constexpr COLORREF kAccentColor = RGB(116, 205, 240);
constexpr COLORREF kDividerColor = RGB(53, 65, 82);
constexpr COLORREF kHoverColor = RGB(53, 70, 91);
constexpr COLORREF kPrimaryText = RGB(14, 29, 43);
HWND g_window = nullptr;
HWND g_hostEdit = nullptr;
HWND g_nameEdit = nullptr;
HWND g_transcript = nullptr;
HWND g_messageEdit = nullptr;
HWND g_status = nullptr;
COLORREF g_statusColor = kMutedColor;
HWND g_draftCount = nullptr;
HWND g_conversationCount = nullptr;
std::size_t g_lineCount = 0;
HFONT g_uiFont = nullptr;
HFONT g_titleFont = nullptr;
HFONT g_sectionFont = nullptr;
HBRUSH g_canvasBrush = nullptr;
HBRUSH g_fieldBrush = nullptr;
std::atomic<SOCKET> g_listener{INVALID_SOCKET};
std::atomic<SOCKET> g_client{INVALID_SOCKET};
std::atomic<bool> g_running{true};
std::atomic<bool> g_sharedEnabled{false};
std::mutex g_clientsMutex;
std::mutex g_clientSendMutex;
std::mutex g_workerThreadsMutex;
std::vector<SOCKET> g_clients;
std::vector<std::thread> g_clientThreads;
std::thread g_serverThread;
std::thread g_connectorThread;
HANDLE g_mapping = nullptr;
HANDLE g_semaphore = nullptr;
SharedRoom* g_room = nullptr;
LONG64 g_lastSequence = 0;

std::wstring WindowText(HWND control) {
    const int length = GetWindowTextLengthW(control);
    std::wstring value(static_cast<std::size_t>(length) + 1, L'\0');
    GetWindowTextW(control, value.data(), length + 1);
    value.resize(static_cast<std::size_t>(length));
    return value;
}

std::string ToUtf8(const std::wstring& value) {
    if (value.empty()) return {};
    const int size = WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (size <= 1) return {};
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.c_str(), -1, result.data(), size, nullptr, nullptr);
    result.resize(static_cast<std::size_t>(size - 1));
    return result;
}

std::wstring FromUtf8(const char* value, int length) {
    if (length <= 0) return {};
    const int size = MultiByteToWideChar(CP_UTF8, 0, value, length, nullptr, 0);
    if (size <= 0) return L"[message decoding error]";
    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value, length, result.data(), size);
    return result;
}

void PostText(UINT message, std::wstring text) {
    if (!g_running.load() || !g_window) return;
    auto* copy = new std::wstring(std::move(text));
    if (!PostMessageW(g_window, message, 0, reinterpret_cast<LPARAM>(copy))) delete copy;
}

void AppendLine(const std::wstring& line) {
    ++g_lineCount;
    EnableWindow(GetDlgItem(g_window, kClearButton), TRUE);
    EnableWindow(GetDlgItem(g_window, kCopyButton), TRUE);
    if (g_conversationCount) {
        const std::wstring count = std::to_wstring(g_lineCount) + (g_lineCount == 1 ? L" message" : L" messages");
        SetWindowTextW(g_conversationCount, count.c_str());
    }
    SCROLLINFO scroll{};
    scroll.cbSize = sizeof(scroll);
    scroll.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    const bool hasScroll = GetScrollInfo(g_transcript, SB_VERT, &scroll) != FALSE;
    const bool atBottom = !hasScroll || scroll.nPos + static_cast<int>(scroll.nPage) >= scroll.nMax + 1;
    const LRESULT firstVisible = SendMessageW(g_transcript, EM_GETFIRSTVISIBLELINE, 0, 0);
    DWORD selectionStart = 0, selectionEnd = 0;
    SendMessageW(g_transcript, EM_GETSEL, reinterpret_cast<WPARAM>(&selectionStart), reinterpret_cast<LPARAM>(&selectionEnd));
    const int end = GetWindowTextLengthW(g_transcript);
    SendMessageW(g_transcript, EM_SETSEL, end, end);
    SendMessageW(g_transcript, EM_REPLACESEL, FALSE, reinterpret_cast<LPARAM>((line + L"\r\n").c_str()));
    if (selectionStart != selectionEnd || !atBottom) {
        SendMessageW(g_transcript, EM_SETSEL, selectionStart, selectionEnd);
        const LRESULT current = SendMessageW(g_transcript, EM_GETFIRSTVISIBLELINE, 0, 0);
        SendMessageW(g_transcript, EM_LINESCROLL, 0, firstVisible - current);
    } else {
        SendMessageW(g_transcript, EM_SCROLLCARET, 0, 0);
    }
}

void SetStatus(const std::wstring& text) {
    const bool warning = text.find(L"failed") != std::wstring::npos ||
                         text.find(L"Could not") != std::wstring::npos ||
                         text.find(L"busy") != std::wstring::npos;
    const bool success = text.find(L"Connected") != std::wstring::npos ||
                         text.find(L"listening") != std::wstring::npos ||
                         text.find(L"active") != std::wstring::npos ||
                         text.find(L"sent") != std::wstring::npos;
    g_statusColor = warning ? kWarningColor : success ? kSuccessColor : kMutedColor;
    SetWindowTextW(g_status, text.c_str());
    InvalidateRect(g_status, nullptr, TRUE);
}

void RemoveClient(SOCKET client) {
    std::lock_guard<std::mutex> lock(g_clientsMutex);
    const auto it = std::find(g_clients.begin(), g_clients.end(), client);
    if (it != g_clients.end()) {
        g_clients.erase(it);
        shutdown(client, SD_BOTH);
        closesocket(client);
    }
}

bool SendAll(SOCKET socket, const char* data, std::size_t size) {
    std::size_t sent = 0;
    while (sent < size) {
        const int result = send(socket, data + sent, static_cast<int>(size - sent), 0);
        if (result <= 0) return false;
        sent += static_cast<std::size_t>(result);
    }
    return true;
}

void Broadcast(const std::string& line) {
    std::lock_guard<std::mutex> lock(g_clientsMutex);
    for (auto it = g_clients.begin(); it != g_clients.end();) {
        const SOCKET client = *it;
        if (!SendAll(client, line.data(), line.size())) {
            shutdown(client, SD_BOTH);
            closesocket(client);
            it = g_clients.erase(it);
        } else {
            ++it;
        }
    }
}

void ClientWorker(SOCKET client) {
    std::array<char, 1024> buffer{};
    std::string pending;
    while (g_running.load()) {
        const int received = recv(client, buffer.data(), static_cast<int>(buffer.size()), 0);
        if (received <= 0) break;
        pending.append(buffer.data(), static_cast<std::size_t>(received));
        std::size_t newline = 0;
        while ((newline = pending.find('\n')) != std::string::npos) {
            std::string line = pending.substr(0, newline);
            pending.erase(0, newline + 1);
            if (line.size() > kMaxWireMessageBytes) continue;
            PostText(kChatMessage, FromUtf8(line.data(), static_cast<int>(line.size())));
            line.push_back('\n');
            Broadcast(line);
        }
        if (pending.size() > kMaxWireMessageBytes) pending.clear();
    }
    RemoveClient(client);
    PostText(kStatusMessage, L"A network client disconnected.");
}

void ServerWorker() {
    SOCKET listener = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listener == INVALID_SOCKET) {
        PostText(kStatusMessage, L"Could not create the TCP server socket.");
        return;
    }
    g_listener.store(listener);
    if (!g_running.load()) {
        SOCKET expected = listener;
        if (g_listener.compare_exchange_strong(expected, INVALID_SOCKET)) closesocket(listener);
        return;
    }
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(kPort);
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(listener, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR ||
        listen(listener, SOMAXCONN) == SOCKET_ERROR) {
        if (g_running.load()) PostText(kStatusMessage, L"Could not bind port 5050. Is another server already using it?");
        SOCKET expected = listener;
        if (g_listener.compare_exchange_strong(expected, INVALID_SOCKET)) closesocket(listener);
        return;
    }
    if (g_running.load()) PostText(kStatusMessage, L"TCP server listening on port 5050.");
    while (g_running.load()) {
        SOCKET client = accept(listener, nullptr, nullptr);
        if (client == INVALID_SOCKET) {
            if (g_running.load()) PostText(kStatusMessage, L"The server stopped accepting connections.");
            break;
        }
        if (!g_running.load()) {
            closesocket(client);
            break;
        }
        {
            std::lock_guard<std::mutex> lock(g_clientsMutex);
            if (!g_running.load()) {
                closesocket(client);
                break;
            }
            g_clients.push_back(client);
        }
        const DWORD sendTimeoutMs = 2000;
        setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&sendTimeoutMs), sizeof(sendTimeoutMs));
        PostText(kStatusMessage, L"A network client connected.");
        {
            std::lock_guard<std::mutex> lock(g_workerThreadsMutex);
            g_clientThreads.emplace_back(ClientWorker, client);
        }
    }
    SOCKET expected = listener;
    if (g_listener.compare_exchange_strong(expected, INVALID_SOCKET)) closesocket(listener);
}

void ClientWorker(std::wstring host) {
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;
    addrinfo* addresses = nullptr;
    const std::string hostUtf8 = ToUtf8(host);
    const std::string port = std::to_string(kPort);
    if (getaddrinfo(hostUtf8.c_str(), port.c_str(), &hints, &addresses) != 0) {
        PostText(kStatusMessage, L"Could not resolve the server address.");
        return;
    }
    SOCKET client = INVALID_SOCKET;
    for (addrinfo* current = addresses; current && g_running.load(); current = current->ai_next) {
        client = socket(current->ai_family, current->ai_socktype, current->ai_protocol);
        if (client == INVALID_SOCKET) continue;
        u_long nonBlocking = 1;
        if (ioctlsocket(client, FIONBIO, &nonBlocking) == SOCKET_ERROR) {
            closesocket(client);
            client = INVALID_SOCKET;
            continue;
        }
        const int connectResult = connect(client, current->ai_addr, static_cast<int>(current->ai_addrlen));
        const int connectError = connectResult == 0 ? 0 : WSAGetLastError();
        bool connected = connectResult == 0;
        if (!connected && (connectError == WSAEWOULDBLOCK || connectError == WSAEINPROGRESS)) {
            fd_set writeSet;
            FD_ZERO(&writeSet);
            FD_SET(client, &writeSet);
            timeval timeout{3, 0};
            const int ready = select(0, nullptr, &writeSet, nullptr, &timeout);
            if (ready > 0) {
                int socketError = 0;
                int errorSize = sizeof(socketError);
                connected = getsockopt(client, SOL_SOCKET, SO_ERROR,
                                       reinterpret_cast<char*>(&socketError), &errorSize) == 0 && socketError == 0;
            }
        }
        if (connected) {
            nonBlocking = 0;
            if (ioctlsocket(client, FIONBIO, &nonBlocking) == SOCKET_ERROR) {
                closesocket(client);
                client = INVALID_SOCKET;
                continue;
            }
            break;
        }
        if (client != INVALID_SOCKET) closesocket(client);
        client = INVALID_SOCKET;
    }
    freeaddrinfo(addresses);
    if (client == INVALID_SOCKET) {
        PostText(kStatusMessage, L"Connection failed. Check the server address and port 5050.");
        return;
    }
    const DWORD sendTimeoutMs = 2000;
    setsockopt(client, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&sendTimeoutMs), sizeof(sendTimeoutMs));
    {
        std::lock_guard<std::mutex> lock(g_clientSendMutex);
        if (!g_running.load()) {
            closesocket(client);
            return;
        }
        g_client.store(client);
    }
    PostText(kStatusMessage, L"Connected to the TCP chat server.");
    std::array<char, 1024> buffer{};
    std::string pending;
    while (g_running.load()) {
        const int received = recv(client, buffer.data(), static_cast<int>(buffer.size()), 0);
        if (received <= 0) break;
        pending.append(buffer.data(), static_cast<std::size_t>(received));
        std::size_t newline = 0;
        while ((newline = pending.find('\n')) != std::string::npos) {
            const std::string line = pending.substr(0, newline);
            pending.erase(0, newline + 1);
            if (line.size() > kMaxWireMessageBytes) continue;
            PostText(kChatMessage, FromUtf8(line.data(), static_cast<int>(line.size())));
        }
        if (pending.size() > kMaxWireMessageBytes) pending.clear();
    }
    {
        std::lock_guard<std::mutex> lock(g_clientSendMutex);
        SOCKET expected = client;
        if (g_client.compare_exchange_strong(expected, INVALID_SOCKET)) {
            shutdown(client, SD_BOTH);
            closesocket(client);
        }
    }
    PostText(kStatusMessage, L"Disconnected from the TCP chat server.");
}

void CloseSharedRoom() {
    g_sharedEnabled = false;
    if (g_room) UnmapViewOfFile(g_room);
    g_room = nullptr;
    if (g_mapping) CloseHandle(g_mapping);
    g_mapping = nullptr;
    if (g_semaphore) CloseHandle(g_semaphore);
    g_semaphore = nullptr;
}

bool StartSharedRoom() {
    g_mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0,
                                   static_cast<DWORD>(sizeof(SharedRoom)), L"Local\\OSChatSystemsRoomV2");
    if (!g_mapping) return false;
    g_room = static_cast<SharedRoom*>(MapViewOfFile(g_mapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(SharedRoom)));
    if (!g_room) {
        CloseHandle(g_mapping);
        g_mapping = nullptr;
        return false;
    }
    g_semaphore = CreateSemaphoreW(nullptr, 1, 1, L"Local\\OSChatSystemsSemaphoreV2");
    if (!g_semaphore || WaitForSingleObject(g_semaphore, 2000) != WAIT_OBJECT_0) {
        CloseSharedRoom();
        return false;
    }
    if (g_room->magic != kSharedMagic) {
        ZeroMemory(g_room, sizeof(SharedRoom));
        g_room->magic = kSharedMagic;
    }
    g_lastSequence = g_room->sequence;
    ReleaseSemaphore(g_semaphore, 1, nullptr);
    g_sharedEnabled = true;
    if (!SetTimer(g_window, 1, 200, nullptr)) {
        CloseSharedRoom();
        return false;
    }
    return true;
}

void PollSharedRoom() {
    if (!g_sharedEnabled.load() || !g_room || !g_semaphore) return;
    if (WaitForSingleObject(g_semaphore, 0) != WAIT_OBJECT_0) return;
    const LONG64 latest = g_room->sequence;
    const LONG64 firstSequence = (latest - g_lastSequence > static_cast<LONG64>(kMessageCapacity))
        ? latest - static_cast<LONG64>(kMessageCapacity) + 1 : g_lastSequence + 1;
    std::vector<std::wstring> received;
    for (LONG64 sequence = firstSequence; sequence <= latest; ++sequence) {
        const SharedMessage& message = g_room->messages[static_cast<std::size_t>((sequence - 1) % kMessageCapacity)];
        received.emplace_back(std::wstring(message.sender) + L": " + message.text);
    }
    g_lastSequence = latest;
    ReleaseSemaphore(g_semaphore, 1, nullptr);
    for (const auto& line : received) PostText(kChatMessage, line);
}

bool SendSharedMessage(const std::wstring& sender, const std::wstring& text, LONG64& writtenSequence) {
    if (!g_room || !g_semaphore || WaitForSingleObject(g_semaphore, 2000) != WAIT_OBJECT_0) return false;
    const LONG64 sequence = ++g_room->sequence;
    SharedMessage& message = g_room->messages[static_cast<std::size_t>((sequence - 1) % kMessageCapacity)];
    wcsncpy_s(message.sender, sender.c_str(), _TRUNCATE);
    wcsncpy_s(message.text, text.c_str(), _TRUNCATE);
    writtenSequence = sequence;
    ReleaseSemaphore(g_semaphore, 1, nullptr);
    return true;
}

void CreateInterfaceResources() {
    g_uiFont = CreateFontW(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    g_titleFont = CreateFontW(-24, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                              OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    g_sectionFont = CreateFontW(-16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    g_canvasBrush = CreateSolidBrush(kCanvasColor);
    g_fieldBrush = CreateSolidBrush(kFieldColor);
}

WNDPROC g_buttonProcedure = nullptr;
constexpr wchar_t kButtonHoverProperty[] = L"OSChatButtonHover";

LRESULT CALLBACK ButtonProcedure(HWND button, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == WM_ENABLE) {
        if (!wParam) RemovePropW(button, kButtonHoverProperty);
        InvalidateRect(button, nullptr, FALSE);
    }
    if (message == WM_MOUSEMOVE && !GetPropW(button, kButtonHoverProperty)) {
        TRACKMOUSEEVENT tracking{sizeof(TRACKMOUSEEVENT), TME_LEAVE, button, 0};
        if (TrackMouseEvent(&tracking)) {
            SetPropW(button, kButtonHoverProperty, reinterpret_cast<HANDLE>(1));
            InvalidateRect(button, nullptr, FALSE);
        }
    } else if (message == WM_MOUSELEAVE) {
        RemovePropW(button, kButtonHoverProperty);
        InvalidateRect(button, nullptr, FALSE);
    } else if (message == WM_NCDESTROY) {
        RemovePropW(button, kButtonHoverProperty);
    }
    return CallWindowProcW(g_buttonProcedure, button, message, wParam, lParam);
}

void DrawInterfaceButton(const DRAWITEMSTRUCT& item) {
    HDC dc = item.hDC;
    RECT bounds = item.rcItem;
    const bool primary = item.CtlID == kSendButton;
    const bool compact = item.CtlID == kClearDraftButton || item.CtlID == kHelpButton || item.CtlID == kCopyButton || item.CtlID == kClearButton;
    const bool disabled = (item.itemState & ODS_DISABLED) != 0;
    const bool pressed = (item.itemState & ODS_SELECTED) != 0;
    const bool hovered = !disabled && (GetPropW(item.hwndItem, kButtonHoverProperty) != nullptr ||
                                       (item.itemState & ODS_HOTLIGHT) != 0);
    const COLORREF fill = disabled ? kFieldColor : pressed ? kPressedColor : hovered ? kHoverColor : primary ? kPrimaryColor : kButtonColor;
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, primary && !disabled ? 2 : 1, primary && !disabled ? kAccentColor : kButtonBorder);
    HGDIOBJ oldBrush = SelectObject(dc, brush ? brush : GetStockObject(DC_BRUSH));
    HGDIOBJ oldPen = SelectObject(dc, pen ? pen : GetStockObject(DC_PEN));
    if (!brush) SetDCBrushColor(dc, fill);
    if (!pen) SetDCPenColor(dc, kButtonBorder);
    RoundRect(dc, bounds.left, bounds.top, bounds.right, bounds.bottom, compact ? 8 : 12, compact ? 8 : 12);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    if (pen) DeleteObject(pen);
    if (brush) DeleteObject(brush);
    wchar_t caption[128]{};
    GetWindowTextW(item.hwndItem, caption, 128);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, disabled ? kMutedColor : primary && !pressed && !hovered ? kPrimaryText : kTextColor);
    HFONT font = g_uiFont ? g_uiFont : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    HGDIOBJ oldFont = SelectObject(dc, font);
    InflateRect(&bounds, -4, 0);
    DrawTextW(dc, caption, -1, &bounds, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    SelectObject(dc, oldFont);
    if ((item.itemState & ODS_FOCUS) && !(item.itemState & ODS_NOFOCUSRECT)) {
        RECT focus = item.rcItem;
        InflateRect(&focus, -4, -4);
        HPEN focusPen = CreatePen(PS_DOT, 1, primary && !pressed && !hovered ? kPrimaryText : kAccentColor);
        if (focusPen) {
            HGDIOBJ previousPen = SelectObject(dc, focusPen);
            HGDIOBJ previousBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
            RoundRect(dc, focus.left, focus.top, focus.right, focus.bottom, 8, 8);
            SelectObject(dc, previousBrush);
            SelectObject(dc, previousPen);
            DeleteObject(focusPen);
        }
    }
}

void CreateControls(HWND window) {
    const HFONT font = g_uiFont ? g_uiFont : static_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    auto control = [&](DWORD exStyle, const wchar_t* type, const wchar_t* text, DWORD style, int id) {
        HWND handle = CreateWindowExW(exStyle, type, text, style, 0, 0, 0, 0, window,
                                      reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), nullptr, nullptr);
        if (handle && lstrcmpW(type, L"BUTTON") == 0) {
            const auto previous = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(handle, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(ButtonProcedure)));
            if (previous) g_buttonProcedure = previous;
        }
        SendMessageW(handle, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
        return handle;
    };
    HWND heading = control(0, L"STATIC", L"OS Chat Systems", WS_CHILD | WS_VISIBLE, kHeadingLabel);
    if (g_titleFont) SendMessageW(heading, WM_SETFONT, reinterpret_cast<WPARAM>(g_titleFont), TRUE);
    control(0, L"STATIC", L"TCP network chat  /  Local shared-memory chat", WS_CHILD | WS_VISIBLE, kSubtitleLabel);
    HWND connectionHeading = control(0, L"STATIC", L"Connection settings", WS_CHILD | WS_VISIBLE, kConnectionLabel);
    if (g_sectionFont) SendMessageW(connectionHeading, WM_SETFONT, reinterpret_cast<WPARAM>(g_sectionFont), TRUE);
    control(0, L"STATIC", L"Name", WS_CHILD | WS_VISIBLE, kNameLabel);
    g_nameEdit = control(WS_EX_CLIENTEDGE, L"EDIT", L"Guest", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, kNameEdit);
    SendMessageW(g_nameEdit, kSetCueBanner, FALSE, reinterpret_cast<LPARAM>(L"Your name"));
    SendMessageW(g_nameEdit, EM_SETLIMITTEXT, 31, 0);
    SendMessageW(g_nameEdit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(9, 9));
    control(0, L"STATIC", L"Server address", WS_CHILD | WS_VISIBLE, kHostLabel);
    g_hostEdit = control(WS_EX_CLIENTEDGE, L"EDIT", L"127.0.0.1", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, kHostEdit);
    SendMessageW(g_hostEdit, EM_SETLIMITTEXT, 253, 0);
    SendMessageW(g_hostEdit, kSetCueBanner, FALSE, reinterpret_cast<LPARAM>(L"Server IP or hostname"));
    SendMessageW(g_hostEdit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(9, 9));
    control(0, L"STATIC", L"TCP port 5050", WS_CHILD | WS_VISIBLE, kPortLabel);
    control(0, L"BUTTON", L"Start TCP Server", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, kServerButton);
    control(0, L"BUTTON", L"Connect", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, kConnectButton);
    control(0, L"BUTTON", L"Open Shared Memory Chat", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, kSharedButton);
    HWND statusHeading = control(0, L"STATIC", L"Status", WS_CHILD | WS_VISIBLE, kStatusLabel);
    if (g_sectionFont) SendMessageW(statusHeading, WM_SETFONT, reinterpret_cast<WPARAM>(g_sectionFont), TRUE);
    g_status = control(0, L"STATIC", L"Start a TCP server, connect to one, or open shared memory chat.", WS_CHILD | WS_VISIBLE | SS_ENDELLIPSIS, 0);
    HWND conversationHeading = control(0, L"STATIC", L"Conversation", WS_CHILD | WS_VISIBLE, kTranscriptLabel);
    if (g_sectionFont) SendMessageW(conversationHeading, WM_SETFONT, reinterpret_cast<WPARAM>(g_sectionFont), TRUE);
    g_conversationCount = control(0, L"STATIC", L"No messages yet", WS_CHILD | WS_VISIBLE, 121);
    g_transcript = control(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL |
                           ES_READONLY | WS_VSCROLL | WS_TABSTOP, kTranscript);
    SendMessageW(g_transcript, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(12, 12));
    HWND composeHeading = control(0, L"STATIC", L"Message  /  Enter to send  /  Esc to clear", WS_CHILD | WS_VISIBLE | SS_ENDELLIPSIS, kComposeLabel);
    if (g_sectionFont) SendMessageW(composeHeading, WM_SETFONT, reinterpret_cast<WPARAM>(g_sectionFont), TRUE);
    g_draftCount = control(0, L"STATIC", L"0 / 900 chars", WS_CHILD | WS_VISIBLE | SS_RIGHT, kDraftCountLabel);
    g_messageEdit = control(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL, kMessageEdit);
    SendMessageW(g_messageEdit, EM_SETLIMITTEXT, 900, 0);
    SendMessageW(g_messageEdit, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(12, 12));
    SendMessageW(g_messageEdit, kSetCueBanner, FALSE, reinterpret_cast<LPARAM>(L"Write a message..."));
    control(0, L"BUTTON", L"Clear draft (Esc)", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW | WS_DISABLED, kClearDraftButton);
    control(0, L"BUTTON", L"Send", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW | WS_DISABLED, kSendButton);
    control(0, L"BUTTON", L"Clear view", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW | WS_DISABLED, kClearButton);
    control(0, L"BUTTON", L"Copy chat", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW | WS_DISABLED, kCopyButton);
    control(0, L"BUTTON", L"Help", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW, kHelpButton);
}

void LayoutControls(HWND window) {
    RECT client{};
    GetClientRect(window, &client);
    const int width = client.right;
    const int height = client.bottom;
    constexpr int margin = kPageMargin;
    constexpr int row = kInputHeight;
    constexpr int gap = kControlGap;
    constexpr int headerHeight = 76;
    MoveWindow(GetDlgItem(window, kHeadingLabel), margin, margin, width - 2 * margin, 36, TRUE);
    MoveWindow(GetDlgItem(window, kSubtitleLabel), margin, margin + 36, width - 2 * margin, 22, TRUE);
    const int sectionY = margin + headerHeight;
    MoveWindow(GetDlgItem(window, kConnectionLabel), margin, sectionY, 180, 22, TRUE);
    const int labelY = sectionY + 26;
    MoveWindow(GetDlgItem(window, kNameLabel), margin, labelY + (row - 20) / 2, 42, 20, TRUE);
    MoveWindow(g_nameEdit, margin + 50, labelY, 132, row, TRUE);
    MoveWindow(GetDlgItem(window, kHostLabel), margin + 198, labelY + (row - 20) / 2, 94, 20, TRUE);
    const int hostWidth = (std::max)(170, width - 2 * margin - 390);
    MoveWindow(g_hostEdit, margin + 298, labelY, hostWidth, row, TRUE);
    MoveWindow(GetDlgItem(window, kPortLabel), margin + 310 + hostWidth, labelY + (row - 20) / 2, 75, 20, TRUE);
    const int buttonY = labelY + row + gap + kSectionGap;
    MoveWindow(GetDlgItem(window, kServerButton), margin, buttonY, 160, 38, TRUE);
    MoveWindow(GetDlgItem(window, kConnectButton), margin + 170, buttonY, 108, 38, TRUE);
    MoveWindow(GetDlgItem(window, kSharedButton), margin + 288, buttonY, 230, 38, TRUE);
    MoveWindow(GetDlgItem(window, kStatusLabel), margin, buttonY + 46, 56, 22, TRUE);
    MoveWindow(g_status, margin + 64, buttonY + 46, width - 2 * margin - 64, 22, TRUE);
    MoveWindow(GetDlgItem(window, kClearButton), width - margin - 312, buttonY + 78, 104, 32, TRUE);
    MoveWindow(GetDlgItem(window, kCopyButton), width - margin - 200, buttonY + 78, 96, 32, TRUE);
    MoveWindow(GetDlgItem(window, kHelpButton), width - margin - 96, buttonY + 78, 96, 32, TRUE);
    MoveWindow(GetDlgItem(window, kTranscriptLabel), margin, buttonY + 82, 112, 22, TRUE);
    MoveWindow(g_conversationCount, margin + 120, buttonY + 82, 150, 22, TRUE);
    const int transcriptY = buttonY + 118;
    const int bottomRow = 50;
    const int composerY = height - bottomRow - margin;
    MoveWindow(GetDlgItem(window, kComposeLabel), margin, composerY - 28, (std::max)(120, width - 2 * margin - 250), 20, TRUE);
    MoveWindow(g_draftCount, width - margin - 110, composerY - 28, 110, 20, TRUE);
    MoveWindow(GetDlgItem(window, kClearDraftButton), width - margin - 238, composerY - 32, 118, 26, TRUE);
    MoveWindow(g_transcript, margin, transcriptY, width - 2 * margin, height - transcriptY - bottomRow - margin - 28, TRUE);
    MoveWindow(g_messageEdit, margin, height - bottomRow - margin, width - 2 * margin - 120, bottomRow, TRUE);
    MoveWindow(GetDlgItem(window, kSendButton), width - margin - 110, height - bottomRow - margin, 110, bottomRow, TRUE);
}

void Shutdown() {
    if (!g_running.exchange(false)) return;
    KillTimer(g_window, 1);
    const SOCKET listener = g_listener.exchange(INVALID_SOCKET);
    if (listener != INVALID_SOCKET) {
        shutdown(listener, SD_BOTH);
        closesocket(listener);
    }
    {
        std::lock_guard<std::mutex> clientLock(g_clientSendMutex);
        const SOCKET clientSocket = g_client.exchange(INVALID_SOCKET);
        if (clientSocket != INVALID_SOCKET) {
            shutdown(clientSocket, SD_BOTH);
            closesocket(clientSocket);
        }
    }
    {
        std::lock_guard<std::mutex> lock(g_clientsMutex);
        for (SOCKET client : g_clients) {
            shutdown(client, SD_BOTH);
            closesocket(client);
        }
        g_clients.clear();
    }
    if (g_serverThread.joinable()) g_serverThread.join();
    if (g_connectorThread.joinable()) g_connectorThread.join();
    {
        std::lock_guard<std::mutex> threadsLock(g_workerThreadsMutex);
        for (std::thread& clientThread : g_clientThreads)
            if (clientThread.joinable()) clientThread.join();
        g_clientThreads.clear();
    }
    CloseSharedRoom();
    if (g_uiFont) DeleteObject(g_uiFont);
    if (g_titleFont) DeleteObject(g_titleFont);
    if (g_sectionFont) DeleteObject(g_sectionFont);
    if (g_canvasBrush) DeleteObject(g_canvasBrush);
    if (g_fieldBrush) DeleteObject(g_fieldBrush);
    WSACleanup();
}

LRESULT CALLBACK WindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_ERASEBKGND: {
        if (!g_canvasBrush) break;
        RECT area{};
        GetClientRect(window, &area);
        HDC dc = reinterpret_cast<HDC>(wParam);
        FillRect(dc, &area, g_canvasBrush);
        auto bottomOf = [&](int id) {
            RECT rect{};
            HWND child = GetDlgItem(window, id);
            if (!child || !GetWindowRect(child, &rect)) return 0L;
            MapWindowPoints(nullptr, window, reinterpret_cast<POINT*>(&rect), 2);
            return rect.bottom;
        };
        const LONG headerRuleY = bottomOf(kSubtitleLabel) + 3;
        const LONG statusRuleY = bottomOf(kStatusLabel) + 4;
        if (headerRuleY > 3 && statusRuleY > headerRuleY) {
            HBRUSH divider = CreateSolidBrush(kDividerColor);
            RECT rule{ kPageMargin, headerRuleY, area.right - kPageMargin, headerRuleY + 1 };
            RECT lower{ kPageMargin, statusRuleY, area.right - kPageMargin, statusRuleY + 1 };
            if (divider) { FillRect(dc, &rule, divider); FillRect(dc, &lower, divider); DeleteObject(divider); }
            HBRUSH highlight = CreateSolidBrush(kAccentColor);
            RECT accent{ kPageMargin, headerRuleY, kPageMargin + 64, headerRuleY + 2 };
            if (highlight) { FillRect(dc, &accent, highlight); DeleteObject(highlight); }
        }
        return 1;
    }
    case WM_DRAWITEM: {
        auto* item = reinterpret_cast<DRAWITEMSTRUCT*>(lParam);
        if (item && item->CtlType == ODT_BUTTON) {
            DrawInterfaceButton(*item);
            return TRUE;
        }
        break;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT: {
        HDC dc = reinterpret_cast<HDC>(wParam);
        const bool field = message == WM_CTLCOLOREDIT || reinterpret_cast<HWND>(lParam) == g_transcript;
        const bool heading = reinterpret_cast<HWND>(lParam) == GetDlgItem(window, kHeadingLabel);
        const bool statusLabel = reinterpret_cast<HWND>(lParam) == GetDlgItem(window, kStatusLabel) ||
                                 reinterpret_cast<HWND>(lParam) == GetDlgItem(window, kTranscriptLabel);
        const bool nearLimit = reinterpret_cast<HWND>(lParam) == g_draftCount && g_messageEdit && GetWindowTextLengthW(g_messageEdit) >= 850;
        const bool connectionLabel = reinterpret_cast<HWND>(lParam) == GetDlgItem(window, kConnectionLabel);
        SetTextColor(dc, nearLimit ? kAccentColor : (field || heading || statusLabel || connectionLabel) ? kTextColor : kMutedColor);
        if (reinterpret_cast<HWND>(lParam) == GetDlgItem(window, kSubtitleLabel)) SetTextColor(dc, kAccentColor);
        if (reinterpret_cast<HWND>(lParam) == g_status) SetTextColor(dc, g_statusColor);
        SetBkColor(dc, field ? kFieldColor : kCanvasColor);
        HBRUSH brush = field ? g_fieldBrush : g_canvasBrush;
        if (brush) return reinterpret_cast<LRESULT>(brush);
        break;
    }
    case WM_CREATE:
        g_window = window;
        CreateInterfaceResources();
        CreateControls(window);
        SetFocus(g_nameEdit);
        SendMessageW(g_nameEdit, EM_SETSEL, 0, -1);
        return 0;
    case WM_SIZE:
        if (wParam == SIZE_MINIMIZED) return 0;
        LayoutControls(window);
        InvalidateRect(window, nullptr, TRUE);
        return 0;
    case WM_GETMINMAXINFO: {
        auto* info = reinterpret_cast<MINMAXINFO*>(lParam);
        info->ptMinTrackSize.x = 720;
        info->ptMinTrackSize.y = 560;
        return 0;
    }
    case WM_COMMAND:
        if (HIWORD(wParam) == EN_SETFOCUS && (LOWORD(wParam) == kHostEdit || LOWORD(wParam) == kNameEdit)) {
            SendMessageW(reinterpret_cast<HWND>(lParam), EM_SETSEL, 0, -1);
        }
        if (LOWORD(wParam) == kMessageEdit && HIWORD(wParam) == EN_CHANGE && g_draftCount) {
            const std::wstring count = std::to_wstring(GetWindowTextLengthW(g_messageEdit)) + L" / 900 chars";
            EnableWindow(GetDlgItem(window, kSendButton), GetWindowTextLengthW(g_messageEdit) > 0);
            EnableWindow(GetDlgItem(window, kClearDraftButton), GetWindowTextLengthW(g_messageEdit) > 0);
            SetWindowTextW(g_draftCount, count.c_str());
            InvalidateRect(g_draftCount, nullptr, TRUE);
        }
        switch (LOWORD(wParam)) {
        case kServerButton:
            if (g_serverThread.joinable()) g_serverThread.join();
            g_serverThread = std::thread(ServerWorker);
            EnableWindow(GetDlgItem(window, kServerButton), FALSE);
            return 0;
        case kConnectButton:
            if (g_client.load() == INVALID_SOCKET) {
                EnableWindow(GetDlgItem(window, kConnectButton), FALSE);
                const std::wstring host = WindowText(g_hostEdit);
                if (g_connectorThread.joinable()) g_connectorThread.join();
                g_connectorThread = std::thread([host] { ClientWorker(host); });
            }
            return 0;
        case kSharedButton:
            if (g_sharedEnabled.load()) {
                SetStatus(L"Shared-memory chat is active. Open another copy of this app to chat locally.");
            } else if (StartSharedRoom()) {
                SetStatus(L"Shared-memory chat is active. Open another copy of this app to chat locally.");
            } else {
                SetStatus(L"Could not initialize the shared-memory room or semaphore.");
            }
            return 0;
        case kHelpButton:
            MessageBoxW(window, L"Enter sends a message. Escape clears the draft.\nCtrl+M focuses the message input.\nCtrl+N selects the name.\nCtrl+H selects the server address.\nCtrl+C copies the transcript.\nCtrl+L clears the transcript.\nCtrl+Shift+Backspace clears the draft.\nCopy chat copies the full conversation.\nClear view removes the displayed conversation.\nTab to the conversation to select text with Ctrl+A.", L"Chat Controls", MB_OK | MB_ICONINFORMATION);
            return 0;
        case kCopyButton: {
            const int length = GetWindowTextLengthW(g_transcript);
            if (length == 0) {
                SetStatus(L"The conversation view is empty.");
                SetFocus(g_messageEdit);
                return 0;
            }
            HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, (static_cast<SIZE_T>(length) + 1) * sizeof(wchar_t));
            if (!memory) {
                SetStatus(L"Could not allocate memory for the transcript.");
                return 0;
            }
            auto* text = static_cast<wchar_t*>(GlobalLock(memory));
            GetWindowTextW(g_transcript, text, length + 1);
            GlobalUnlock(memory);
            if (!OpenClipboard(window)) {
                GlobalFree(memory);
                SetStatus(L"Could not open the clipboard.");
                SetFocus(g_messageEdit);
                return 0;
            }
            EmptyClipboard();
            if (!SetClipboardData(CF_UNICODETEXT, memory)) {
                CloseClipboard();
                GlobalFree(memory);
                SetStatus(L"Could not place the transcript on the clipboard.");
                return 0;
            }
            CloseClipboard();
            SetStatus(L"Conversation copied to the clipboard.");
            SetFocus(g_messageEdit);
            return 0;
        }
        case kClearButton:
            SetWindowTextW(g_transcript, L"");
            g_lineCount = 0;
            EnableWindow(GetDlgItem(window, kClearButton), FALSE);
            EnableWindow(GetDlgItem(window, kCopyButton), FALSE);
            SetWindowTextW(g_conversationCount, L"No messages yet");
            SetStatus(L"Conversation view cleared.");
            SetFocus(g_messageEdit);
            return 0;
        case kClearDraftButton:
            SetWindowTextW(g_messageEdit, L"");
            SetFocus(g_messageEdit);
            return 0;
        case kSendButton: {
            const std::wstring text = WindowText(g_messageEdit);
            const std::wstring sender = WindowText(g_nameEdit);
            if (text.empty()) return 0;
            const std::wstring name = sender.empty() ? L"Guest" : sender;
            const std::wstring display = name + L": " + text;
            const std::string wire = ToUtf8(display) + "\n";
            bool sent = false;
            if (g_client.load() != INVALID_SOCKET) {
                std::lock_guard<std::mutex> lock(g_clientSendMutex);
                const SOCKET client = g_client.load();
                if (client == INVALID_SOCKET || !SendAll(client, wire.data(), wire.size()))
                    SetStatus(L"Sending failed; check the network connection.");
                else {
                    SetStatus(L"Message sent to the server.");
                    sent = true;
                }
            } else if (g_sharedEnabled.load()) {
                LONG64 writtenSequence = 0;
                if (SendSharedMessage(name, text, writtenSequence)) {
                    AppendLine(L"You: " + text);
                    g_lastSequence = writtenSequence;
                    sent = true;
                } else {
                    SetStatus(L"Shared-memory chat is busy. Please try sending again.");
                }
            } else {
                SetStatus(L"Start or connect a TCP server, or start shared-memory chat first.");
            }
            if (sent) {
                SetWindowTextW(g_messageEdit, L"");
                SetFocus(g_messageEdit);
            }
            return 0;
        }
        }
        break;
    case WM_TIMER:
        if (wParam == 1) PollSharedRoom();
        return 0;
    case kChatMessage: {
        std::unique_ptr<std::wstring> text(reinterpret_cast<std::wstring*>(lParam));
        if (text) AppendLine(*text);
        return 0;
    }
    case kStatusMessage: {
        std::unique_ptr<std::wstring> text(reinterpret_cast<std::wstring*>(lParam));
        if (text) {
            SetStatus(*text);
            if (*text == L"Could not resolve the server address." ||
                *text == L"Connection failed. Check the server address and port 5050." ||
                *text == L"Disconnected from the TCP chat server.")
                EnableWindow(GetDlgItem(window, kConnectButton), TRUE);
            if (*text == L"Could not bind port 5050. Is another server already using it?" ||
                *text == L"Could not create the TCP server socket.")
                EnableWindow(GetDlgItem(window, kServerButton), TRUE);
        }
        return 0;
    }
    case WM_DESTROY:
        Shutdown();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR commandLine, int showCommand) {
    WSADATA winsock{};
    if (WSAStartup(MAKEWORD(2, 2), &winsock) != 0) {
        MessageBoxW(nullptr, L"Windows Sockets could not be initialized.", kWindowTitle, MB_ICONERROR);
        return 1;
    }
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = WindowProcedure;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    windowClass.lpszClassName = kWindowClass;
    if (!RegisterClassW(&windowClass)) {
        WSACleanup();
        return 1;
    }
    HWND window = CreateWindowExW(0, kWindowClass, kWindowTitle, WS_OVERLAPPEDWINDOW,
                                  CW_USEDEFAULT, CW_USEDEFAULT, 860, 640, nullptr, nullptr, instance, nullptr);
    if (!window) {
        WSACleanup();
        return 1;
    }
    ShowWindow(window, showCommand);
    UpdateWindow(window);
    if (commandLine && lstrcmpiW(commandLine, L"--server") == 0)
        PostMessageW(window, WM_COMMAND, MAKEWPARAM(kServerButton, BN_CLICKED), 0);
    else if (commandLine && lstrcmpiW(commandLine, L"--shared") == 0)
        PostMessageW(window, WM_COMMAND, MAKEWPARAM(kSharedButton, BN_CLICKED), 0);
    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        if (message.message == WM_KEYDOWN && message.hwnd == g_messageEdit && message.wParam == VK_RETURN) {
            SendMessageW(window, WM_COMMAND, MAKEWPARAM(kSendButton, BN_CLICKED), 0);
            continue;
        }
        if (message.message == WM_KEYDOWN && (GetKeyState(VK_CONTROL) & 0x8000) && message.wParam == VK_BACK && message.hwnd == g_messageEdit && (GetKeyState(VK_SHIFT) & 0x8000)) {
            SendMessageW(window, WM_COMMAND, MAKEWPARAM(kClearDraftButton, BN_CLICKED), 0);
            continue;
        }
        if (message.message == WM_KEYDOWN && message.hwnd == g_messageEdit && message.wParam == VK_ESCAPE) {
            SendMessageW(window, WM_COMMAND, MAKEWPARAM(kClearDraftButton, BN_CLICKED), 0);
            continue;
        }
        if (message.message == WM_KEYDOWN && message.wParam == VK_F1) {
            MessageBoxW(window, L"Enter sends a message. Escape clears the draft.\nCtrl+M focuses the message input.\nCtrl+N selects the name.\nCtrl+H selects the server address.\nCtrl+C copies the transcript when outside a text field.\nCtrl+L clears the transcript.\nCtrl+Shift+Backspace clears the draft.", L"Chat keyboard help", MB_OK | MB_ICONINFORMATION);
            continue;
        }
        if (message.message == WM_KEYDOWN && (GetKeyState(VK_CONTROL) & 0x8000) && message.wParam == 'M') {
            SetFocus(g_messageEdit);
            continue;
        }
        if (message.message == WM_KEYDOWN && (GetKeyState(VK_CONTROL) & 0x8000) && message.wParam == 'N') {
            SetFocus(g_nameEdit);
            SendMessageW(g_nameEdit, EM_SETSEL, 0, -1);
            continue;
        }
        if (message.message == WM_KEYDOWN && (GetKeyState(VK_CONTROL) & 0x8000) && message.wParam == 'H') {
            SetFocus(g_hostEdit);
            SendMessageW(g_hostEdit, EM_SETSEL, 0, -1);
            continue;
        }
        if (message.message == WM_KEYDOWN && (GetKeyState(VK_CONTROL) & 0x8000) && message.wParam == 'C' && GetFocus() != g_messageEdit && GetFocus() != g_nameEdit && GetFocus() != g_hostEdit && GetFocus() != g_transcript) {
            SendMessageW(window, WM_COMMAND, MAKEWPARAM(kCopyButton, BN_CLICKED), 0);
            continue;
        }
        if (message.message == WM_KEYDOWN && (GetKeyState(VK_CONTROL) & 0x8000) && message.wParam == 'L') {
            SendMessageW(window, WM_COMMAND, MAKEWPARAM(kClearButton, BN_CLICKED), 0);
            continue;
        }
        if (message.message == WM_KEYDOWN && message.hwnd == GetDlgItem(window, kClearButton) && message.wParam == VK_RETURN) {
            SendMessageW(window, WM_COMMAND, MAKEWPARAM(kClearButton, BN_CLICKED), 0);
            SetFocus(g_messageEdit);
            continue;
        }
        if (message.message == WM_KEYDOWN && message.hwnd == g_transcript && (GetKeyState(VK_CONTROL) & 0x8000) && message.wParam == 'A') {
            SendMessageW(g_transcript, EM_SETSEL, 0, -1);
            continue;
        }
        if (message.message == WM_KEYDOWN && message.wParam == VK_TAB) {
            const BOOL previous = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
            HWND next = GetNextDlgTabItem(window, GetFocus(), previous);
            if (next) SetFocus(next);
            continue;
        }
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return static_cast<int>(message.wParam);
}
