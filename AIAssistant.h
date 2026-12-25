#pragma once

#include "Globals.h"

bool supportsConsoleEmojis() {
#ifndef _WIN32
    return true;
#else
    return getenv("WT_SESSION") != nullptr
        || getenv("TERM_PROGRAM") != nullptr
        || getenv("ANSICON") != nullptr;
#endif
}

string formatAiReplyForConsole(const string& text) {
    if (supportsConsoleEmojis()) return text;

    string formatted = text;
    const string replacements[][2] = {
        {"\xE2\x80\x98", "'"},
        {"\xE2\x80\x99", "'"},
        {"\xE2\x80\x9C", "\""},
        {"\xE2\x80\x9D", "\""},
        {"\xE2\x80\x93", "-"},
        {"\xE2\x80\x94", "-"},
        {"\xE2\x80\xA6", "..."}
    };

    for (size_t i = 0; i < sizeof(replacements) / sizeof(replacements[0]); ++i) {
        size_t position = 0;
        while ((position = formatted.find(replacements[i][0], position)) != string::npos) {
            formatted.replace(position, replacements[i][0].size(), replacements[i][1]);
            position += replacements[i][1].size();
        }
    }

    string asciiOnly;
    for (unsigned char character : formatted) {
        if (character < 0x80) asciiOnly += static_cast<char>(character);
    }
    return asciiOnly;
}

#if defined(_WIN32) && defined(__MINGW32__)
extern "C" FILE* _popen(const char* command, const char* mode);
extern "C" int _pclose(FILE* pipe);
#endif


string escapeJson(const string& input) {
    ostringstream escaped;
    const char hexDigits[] = "0123456789abcdef";

    for (unsigned char character : input) {
        switch (character) {
        case '"': escaped << "\\\""; break;
        case '\\': escaped << "\\\\"; break;
        case '\n': escaped << "\\n"; break;
        case '\r': escaped << "\\r"; break;
        case '\t': escaped << "\\t"; break;
        case '\b': escaped << "\\b"; break;
        case '\f': escaped << "\\f"; break;
        default:
            if (character < 0x20) {
                escaped << "\\u00" << hexDigits[character >> 4] << hexDigits[character & 0x0f];
            } else {
                escaped << static_cast<char>(character);
            }
        }
    }

    return escaped.str();
}

void appendUtf8(string& output, unsigned int codePoint) {
    if (codePoint <= 0x7f) {
        output += static_cast<char>(codePoint);
    } else if (codePoint <= 0x7ff) {
        output += static_cast<char>(0xc0 | (codePoint >> 6));
        output += static_cast<char>(0x80 | (codePoint & 0x3f));
    } else if (codePoint <= 0xffff) {
        output += static_cast<char>(0xe0 | (codePoint >> 12));
        output += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3f));
        output += static_cast<char>(0x80 | (codePoint & 0x3f));
    } else {
        output += static_cast<char>(0xf0 | (codePoint >> 18));
        output += static_cast<char>(0x80 | ((codePoint >> 12) & 0x3f));
        output += static_cast<char>(0x80 | ((codePoint >> 6) & 0x3f));
        output += static_cast<char>(0x80 | (codePoint & 0x3f));
    }
}

bool readJsonHexCodeUnit(const string& json, size_t position, unsigned int& codeUnit) {
    if (position + 4 > json.size()) return false;
    codeUnit = 0;
    for (size_t i = position; i < position + 4; ++i) {
        const char character = json[i];
        codeUnit <<= 4;
        if (character >= '0' && character <= '9') codeUnit |= character - '0';
        else if (character >= 'a' && character <= 'f') codeUnit |= character - 'a' + 10;
        else if (character >= 'A' && character <= 'F') codeUnit |= character - 'A' + 10;
        else return false;
    }
    return true;
}

string decodeJsonString(const string& json, size_t start) {
    string decoded;
    for (size_t i = start; i < json.size(); ++i) {
        char character = json[i];
        if (character == '"') return decoded;
        if (character != '\\') {
            decoded += character;
            continue;
        }

        if (++i >= json.size()) return "";
        character = json[i];
        switch (character) {
        case '"': decoded += '"'; break;
        case '\\': decoded += '\\'; break;
        case '/': decoded += '/'; break;
        case 'b': decoded += '\b'; break;
        case 'f': decoded += '\f'; break;
        case 'n': decoded += '\n'; break;
        case 'r': decoded += '\r'; break;
        case 't': decoded += '\t'; break;
        case 'u': {
            unsigned int codePoint;
            if (!readJsonHexCodeUnit(json, i + 1, codePoint)) return "";
            i += 4;
            if (codePoint >= 0xd800 && codePoint <= 0xdbff) {
                if (i + 6 >= json.size() || json[i + 1] != '\\' || json[i + 2] != 'u') return "";
                unsigned int lowSurrogate;
                if (!readJsonHexCodeUnit(json, i + 3, lowSurrogate)
                    || lowSurrogate < 0xdc00 || lowSurrogate > 0xdfff) return "";
                codePoint = 0x10000 + ((codePoint - 0xd800) << 10) + (lowSurrogate - 0xdc00);
                i += 6;
            }
            appendUtf8(decoded, codePoint);
            break;
        }
        default: return "";
        }
    }
    return "";
}

bool isOllamaServerOnline() {
    const string command = "curl -s --connect-timeout 1 --max-time 2 "
        "\"http://localhost:11434/api/tags\"";
#ifdef _WIN32
    FILE* pipe = _popen(command.c_str(), "r");
#else
    FILE* pipe = popen(command.c_str(), "r");
#endif
    if (!pipe) return false;

    string response;
    char buffer[1024];
    while (fgets(buffer, sizeof(buffer), pipe)) {
        response += buffer;
    }
#ifdef _WIN32
    const int curlStatus = _pclose(pipe);
#else
    const int curlStatus = pclose(pipe);
#endif
    return curlStatus == 0 && !response.empty();
}

string askMediNaHealthAI(const vector<pair<string, string>>& chatHistory) {
    ofstream payload("ollama_payload.json", ios::binary);
    if (!payload) {
        return "[ERROR] Unable to create Ollama request payload.";
    }
    payload << "{\"model\":\"gemma3:4b\",\"stream\":false,"
            << "\"options\":{\"temperature\":0.7,\"num_predict\":650},"
            << "\"messages\":["
            << "{\"role\":\"system\",\"content\":\""
            << "You are MediNa AI, a warm, intelligent Health Assistant inside a Pharmacy Management System. "
            << "Maintain full continuity with the ongoing conversation: NEVER re-introduce yourself after the first greeting, "
            << "and always connect follow-up replies directly to what the user just discussed. "
            << "Match your length to the user's intent: keep simple greetings and casual replies brief (1-2 natural sentences), "
            << "and when the user asks for health advice, symptoms, or general information on a condition (like high blood pressure), "
            << "immediately give clear, practical, structured guidance using short numbered points without unnecessary filler. "
            << "Never use ** or ## markdown symbols. Reply in English, or clear Banglish if the user asks for Bangla."
            << "\"}";
    for (size_t i = 0; i < chatHistory.size(); ++i) {
        payload << ",{\"role\":\"" << (chatHistory[i].first == "USER" ? "user" : "assistant")
                << "\",\"content\":\"" << escapeJson(chatHistory[i].second) << "\"}";
    }
    payload << "]}";
    payload.close();
    if (!payload) {
        remove("ollama_payload.json");
        return "[ERROR] Unable to write Ollama request payload.";
    }

    const string command = "curl -s -X POST \"http://localhost:11434/api/chat\" "
        "-H \"Content-Type: application/json\" -d @ollama_payload.json";
#ifdef _WIN32
    FILE* pipe = _popen(command.c_str(), "r");
#else
    FILE* pipe = popen(command.c_str(), "r");
#endif
    if (!pipe) {
        remove("ollama_payload.json");
        return "[OFFLINE] Local Ollama AI server is not running. Please start Ollama on your PC and try again.";
    }

    string response;
    char buffer[4096];
    while (fgets(buffer, sizeof(buffer), pipe)) {
        response += buffer;
    }
#ifdef _WIN32
    const int curlStatus = _pclose(pipe);
#else
    const int curlStatus = pclose(pipe);
#endif
    remove("ollama_payload.json");
    if (curlStatus != 0 || response.empty()) {
        return "[OFFLINE] Local Ollama AI server is not running. Please start Ollama on your PC and try again.";
    }

    const size_t messageKey = response.find("\"message\"");
    const size_t messageStart = messageKey == string::npos
        ? string::npos : response.find('{', messageKey + 9);
    if (messageStart == string::npos) {
        return "[ERROR] Unable to parse Ollama response.";
    }

    size_t messageEnd = string::npos;
    int objectDepth = 0;
    bool insideString = false;
    bool escapeNext = false;
    for (size_t i = messageStart; i < response.size(); ++i) {
        const char character = response[i];
        if (insideString) {
            if (escapeNext) escapeNext = false;
            else if (character == '\\') escapeNext = true;
            else if (character == '"') insideString = false;
            continue;
        }
        if (character == '"') insideString = true;
        else if (character == '{') ++objectDepth;
        else if (character == '}' && --objectDepth == 0) {
            messageEnd = i;
            break;
        }
    }
    if (messageEnd == string::npos) {
        return "[ERROR] Unable to parse Ollama response.";
    }

    size_t contentKey = response.find("\"content\"", messageStart + 1);
    while (contentKey != string::npos && contentKey < messageEnd) {
        size_t keyStart = contentKey;
        while (keyStart > messageStart
            && isspace(static_cast<unsigned char>(response[keyStart - 1]))) {
            --keyStart;
        }
        size_t valueStart = contentKey + 9;
        while (valueStart < messageEnd
            && isspace(static_cast<unsigned char>(response[valueStart]))) {
            ++valueStart;
        }
        if (keyStart > messageStart
            && (response[keyStart - 1] == '{' || response[keyStart - 1] == ',')
            && valueStart < messageEnd && response[valueStart] == ':') {
            ++valueStart;
            while (valueStart < messageEnd
                && isspace(static_cast<unsigned char>(response[valueStart]))) {
                ++valueStart;
            }
            if (valueStart < messageEnd && response[valueStart] == '"') {
                const string reply = decodeJsonString(response, valueStart + 1);
                size_t replyStart = 0;
                while (replyStart < reply.size()
                    && isspace(static_cast<unsigned char>(reply[replyStart]))) {
                    ++replyStart;
                }
                size_t replyEnd = reply.size();
                while (replyEnd > replyStart
                    && isspace(static_cast<unsigned char>(reply[replyEnd - 1]))) {
                    --replyEnd;
                }
                if (replyStart < replyEnd) {
                    return formatAiReplyForConsole(reply.substr(replyStart, replyEnd - replyStart));
                }
            }
        }
        contentKey = response.find("\"content\"", contentKey + 9);
    }

    return "[ERROR] Unable to parse Ollama response.";
}

#if defined(_WIN32) && defined(__MINGW32__)
struct MediNaAiAsyncRequest {
    vector<pair<string, string>> chatHistory;
    string response;
};

unsigned int __stdcall runMediNaAiAsyncRequest(void* context) {
    MediNaAiAsyncRequest* request = static_cast<MediNaAiAsyncRequest*>(context);
    request->response = askMediNaHealthAI(request->chatHistory);
    return 0;
}
#endif

void ensureAIChatHistoryDirectory() {
#ifdef _WIN32
    _mkdir("AI Chat History");
#else
    mkdir("AI Chat History", 0755);
#endif
}

string getChatSessionDateTime() {
    const time_t currentTime = time(0);
    tm* localTime = localtime(&currentTime);
    if (localTime == nullptr) return "";

    char buffer[32];
    if (strftime(buffer, sizeof(buffer), "%d-%m-%Y %I:%M %p", localTime) == 0) return "";
    return string(buffer);
}

string generateChatFilename() {
    ensureAIChatHistoryDirectory();
    const time_t currentTime = time(0);
    tm* localTime = localtime(&currentTime);
    if (localTime == nullptr) return "AI Chat History/Chat.txt";

    char buffer[64];
    strftime(buffer, sizeof(buffer), "Chat_%d-%m-%Y_%I-%M-%S_%p.txt", localTime);
    string filePath = "AI Chat History/" + string(buffer);
    int suffix = 1;
    while (ifstream(filePath).good()) {
        char baseBuffer[64];
        strftime(baseBuffer, sizeof(baseBuffer), "Chat_%d-%m-%Y_%I-%M-%S_%p_", localTime);
        filePath = "AI Chat History/" + string(baseBuffer) + to_string(suffix++) + ".txt";
    }
    return filePath;
}

string sanitizeChatTitle(const string& message) {
    string title;
    for (char character : message) {
        if (character == '\r' || character == '\n' || character == '\t') title += ' ';
        else if (character == '"' || character == '\'') continue;
        else title += character;
    }
    size_t first = title.find_first_not_of(' ');
    if (first == string::npos) return "Untitled Chat";
    title.erase(0, first);
    size_t last = title.find_last_not_of(' ');
    if (last != string::npos) title.erase(last + 1);
    if (title.size() > 38) {
        size_t lastSpace = title.find_last_of(' ', 38);
        if (lastSpace != string::npos && lastSpace > 0) title.erase(lastSpace);
        else title = title.substr(0, 38);
    }
    return title;
}

string generateSmartChatTitle(const vector<pair<string, string>>& chatHistory) {
    string fallbackTitle;
    string firstUserMessage;
    for (const auto& turn : chatHistory) {
        if (turn.first != "USER") continue;
        if (firstUserMessage.empty()) firstUserMessage = turn.second;

        string normalized = turn.second;
        transform(normalized.begin(), normalized.end(), normalized.begin(), [](unsigned char character) {
            return static_cast<char>(tolower(character));
        });
        size_t first = normalized.find_first_not_of(" \t\r\n");
        if (first != string::npos) normalized.erase(0, first);
        size_t last = normalized.find_last_not_of(" \t\r\n");
        if (last != string::npos) normalized.erase(last + 1);

        const char punctuation[] = ".,!?;:\"'()[]{}";
        string greeting = normalized;
        size_t punctuationPosition = 0;
        while ((punctuationPosition = greeting.find_first_of(punctuation, punctuationPosition)) != string::npos) {
            greeting.erase(punctuationPosition, 1);
        }

        const string greetings[] = {
            "hi", "hello", "hey", "salam", "assalamu alaikum",
            "good morning", "how are you"
        };
        bool isGreeting = false;
        for (const string& greetingText : greetings) {
            if (greeting == greetingText) {
                isGreeting = true;
                break;
            }
        }
        if (!isGreeting) {
            fallbackTitle = sanitizeChatTitle(turn.second);
            break;
        }
    }
    if (fallbackTitle.empty()) {
        fallbackTitle = firstUserMessage.empty()
            ? "Untitled Chat" : sanitizeChatTitle(firstUserMessage);
    }

    if (!isOllamaServerOnline()) return fallbackTitle;

    ostringstream prompt;
    prompt << "Conversation:";
    size_t turnCount = 0;
    for (const auto& turn : chatHistory) {
        if (turnCount++ >= 12) break;
        prompt << "\n" << turn.first << ": " << turn.second.substr(0, 500);
    }

    ofstream payload("ollama_title_payload.json", ios::binary);
    if (!payload) return fallbackTitle;
    payload << "{\"model\":\"gemma3:4b\",\"stream\":false,"
            << "\"options\":{\"temperature\":0.3,\"num_predict\":25},"
            << "\"messages\":["
            << "{\"role\":\"system\",\"content\":\""
            << escapeJson("Generate a concise, meaningful 2 to 4 word title summarizing the main topic of this conversation. "
                          "Output ONLY the plain title words with no quotes, no punctuation, no markdown, and no extra text.")
            << "\"},"
            << "{\"role\":\"user\",\"content\":\"" << escapeJson(prompt.str()) << "\"}"
            << "]}";
    payload.close();
    if (!payload) {
        remove("ollama_title_payload.json");
        return fallbackTitle;
    }

    const string command = "curl -s -X POST \"http://localhost:11434/api/chat\" "
        "-H \"Content-Type: application/json\" -d @ollama_title_payload.json";
#ifdef _WIN32
    FILE* pipe = _popen(command.c_str(), "r");
#else
    FILE* pipe = popen(command.c_str(), "r");
#endif
    if (!pipe) {
        remove("ollama_title_payload.json");
        return fallbackTitle;
    }

    string response;
    char buffer[4096];
    while (fgets(buffer, sizeof(buffer), pipe)) response += buffer;
#ifdef _WIN32
    const int curlStatus = _pclose(pipe);
#else
    const int curlStatus = pclose(pipe);
#endif
    remove("ollama_title_payload.json");
    if (curlStatus != 0 || response.empty()) return fallbackTitle;

    size_t contentKey = response.find("\"content\"");
    if (contentKey == string::npos) return fallbackTitle;
    size_t valueStart = response.find('"', contentKey + 9);
    if (valueStart == string::npos) return fallbackTitle;
    string modelTitle = decodeJsonString(response, valueStart + 1);

    string sanitized;
    istringstream words(sanitizeChatTitle(modelTitle));
    string word;
    size_t wordCount = 0;
    while (words >> word && wordCount < 4) {
        string cleanWord;
        for (unsigned char character : word) {
            if (isalnum(character) || character >= 128) cleanWord += static_cast<char>(character);
        }
        if (!cleanWord.empty()) {
            if (wordCount > 0) sanitized += ' ';
            sanitized += cleanWord;
            ++wordCount;
        }
    }
    if (wordCount >= 2 && wordCount <= 4) return sanitized;
    return fallbackTitle;
}

string escapeChatMessage(const string& message) {
    string escaped;
    for (char character : message) {
        if (character == '\\') escaped += "\\\\";
        else if (character == '\n') escaped += "\\n";
        else if (character == '\r') escaped += "\\r";
        else if (character == '|') escaped += "\\|";
        else escaped += character;
    }
    return escaped;
}

string unescapeChatMessage(const string& escaped) {
    string message;
    for (size_t i = 0; i < escaped.size(); ++i) {
        if (escaped[i] == '\\' && i + 1 < escaped.size()) {
            const char next = escaped[i + 1];
            if (next == 'n') message += '\n';
            else if (next == 'r') message += '\r';
            else if (next == '|') message += '|';
            else if (next == '\\') message += '\\';
            else message += next;
            ++i;
        } else {
            message += escaped[i];
        }
    }
    return message;
}

void saveChatSessionToFile(const string& filePath, const string& title,
                           const string& sessionDateTime,
                           const vector<pair<string, string>>& chatHistory,
                           const vector<string>& chatTimestamps) {
    if (chatHistory.empty()) return;
    ensureAIChatHistoryDirectory();

    ofstream chatFile(filePath, ios::trunc);
    if (!chatFile) return;
    chatFile << "TITLE: " << sanitizeChatTitle(title) << '\n';
    chatFile << "DATETIME: " << sessionDateTime << '\n';
    for (size_t i = 0; i < chatHistory.size(); ++i) {
        const string timestamp = i < chatTimestamps.size() ? chatTimestamps[i] : "";
        chatFile << "TURN|" << chatHistory[i].first << "|" << timestamp << "|"
                 << escapeChatMessage(chatHistory[i].second) << '\n';
    }
}

void mediNaAiAssistantPortal() {
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    const size_t consoleWidth = 80;
    const size_t contentWidth = 54;

    auto utf8CharacterLength = [](const string& text, size_t position) {
        const unsigned char lead = static_cast<unsigned char>(text[position]);
        size_t length = 1;
        if (lead >= 0xc2 && lead <= 0xdf) length = 2;
        else if (lead >= 0xe0 && lead <= 0xef) length = 3;
        else if (lead >= 0xf0 && lead <= 0xf4) length = 4;

        if (position + length > text.size()) return static_cast<size_t>(1);
        for (size_t i = 1; i < length; ++i) {
            if ((static_cast<unsigned char>(text[position + i]) & 0xc0) != 0x80) {
                return static_cast<size_t>(1);
            }
        }
        return length;
    };

    auto countUtf8Characters = [&](const string& text) {
        size_t count = 0;
        for (size_t position = 0; position < text.size();) {
            position += utf8CharacterLength(text, position);
            ++count;
        }
        return count;
    };

    auto wrapMessage = [&](const string& message) {
        string cleanMessage;
        for (size_t i = 0; i < message.size();) {
            if (message[i] == '*' && i + 1 < message.size() && message[i + 1] == '*') {
                i += 2;
            } else {
                cleanMessage += message[i++];
            }
        }

        vector<string> lines;
        auto appendWrappedLine = [&](const string& sourceLine) {
            istringstream words(sourceLine);
            string word;
            string line;
            size_t lineCharacters = 0;
            bool hasWords = false;

            while (words >> word) {
                hasWords = true;
                size_t wordCharacters = countUtf8Characters(word);
                while (wordCharacters > contentWidth) {
                    if (!line.empty()) {
                        lines.push_back(line);
                        line.clear();
                        lineCharacters = 0;
                    }

                    size_t chunkBytes = 0;
                    size_t chunkCharacters = 0;
                    while (chunkCharacters < contentWidth) {
                        chunkBytes += utf8CharacterLength(word, chunkBytes);
                        ++chunkCharacters;
                    }
                    lines.push_back(word.substr(0, chunkBytes));
                    word.erase(0, chunkBytes);
                    wordCharacters -= chunkCharacters;
                }

                if (line.empty()) {
                    line = word;
                    lineCharacters = wordCharacters;
                } else if (lineCharacters + 1 + wordCharacters <= contentWidth) {
                    line += " " + word;
                    lineCharacters += 1 + wordCharacters;
                } else {
                    lines.push_back(line);
                    line = word;
                    lineCharacters = wordCharacters;
                }
            }

            if (!line.empty()) {
                lines.push_back(line);
            } else if (!hasWords) {
                lines.push_back("");
            }
        };

        size_t lineStart = 0;
        while (lineStart <= cleanMessage.size()) {
            size_t lineEnd = cleanMessage.find('\n', lineStart);
            if (lineEnd == string::npos) lineEnd = cleanMessage.size();
            string sourceLine = cleanMessage.substr(lineStart, lineEnd - lineStart);
            if (!sourceLine.empty() && sourceLine[sourceLine.size() - 1] == '\r') {
                sourceLine.erase(sourceLine.size() - 1);
            }
            appendWrappedLine(sourceLine);
            if (lineEnd == cleanMessage.size()) break;
            lineStart = lineEnd + 1;
        }

        if (lines.empty()) {
            lines.push_back("");
        }
        return lines;
    };

    auto getChatTimestamp = []() {
        const time_t currentTime = time(0);
        tm* localTime = localtime(&currentTime);
        if (localTime == nullptr) {
            throw runtime_error("Unable to determine the current local time.");
        }

        char timeBuffer[16];
        if (strftime(timeBuffer, sizeof(timeBuffer), "%I:%M %p", localTime) == 0) {
            throw runtime_error("Unable to format the current local time.");
        }
        return string(timeBuffer);
    };

    auto writeTypedText = [&](const string& text) {
        for (size_t position = 0; position < text.size();) {
            const size_t characterLength = utf8CharacterLength(text, position);
            cout.write(text.data() + position, static_cast<streamsize>(characterLength));
            cout.flush();
#ifdef _WIN32
            Sleep(18);
#else
            usleep(18000);
#endif
            position += characterLength;
        }
    };

    auto runMessengerSession = [&](const string& filePath, string& title,
                                   const string& sessionDateTime,
                                   vector<pair<string, string>>& chatHistory,
                                   vector<string>& chatTimestamps) {
        bool serverOnline = isOllamaServerOnline();
        auto renderMessengerUI = [&](bool aiTyping, bool streamNewestReply) {
            clearScreen();
            cout << string(consoleWidth, '=') << "\n";
            cout << "  MediNa AI Health Assistant   "
                 << (serverOnline ? colorGreen("[ONLINE]") : colorRed("[OFFLINE]"))
                 << "            (Type '0' or 'exit' to leave)\n";
            cout << string(consoleWidth, '-') << "\n";
            cout << colorYellow("    Note: AI provides primary guidance only. Visit a hospital for emergencies.") << "\n";
            cout << string(consoleWidth, '=') << "\n";

            for (size_t i = 0; i < chatHistory.size(); ++i) {
                const bool isUser = chatHistory[i].first == "USER";
                const string label = isUser ? "You" : "MediNa AI";
                const string timestamp = i < chatTimestamps.size() ? chatTimestamps[i] : "";
                const size_t labelWidth = label.size() + 3 + timestamp.size();
                cout << string(isUser && labelWidth < consoleWidth ? consoleWidth - labelWidth : 0, ' ')
                     << (isUser ? colorGreen(label) : colorCyan(label))
                     << " | " << timestamp << "\n";

                vector<string> lines = wrapMessage(chatHistory[i].second);
                for (size_t lineIndex = 0; lineIndex < lines.size(); ++lineIndex) {
                    const size_t lineCharacters = countUtf8Characters(lines[lineIndex]);
                    const size_t leftPadding = isUser && lineCharacters < consoleWidth
                        ? consoleWidth - lineCharacters : 0;
                    cout << string(isUser ? leftPadding : 2, ' ');
                    if (streamNewestReply && !isUser && i + 1 == chatHistory.size()) {
                        writeTypedText(lines[lineIndex]);
                    } else {
                        cout << lines[lineIndex];
                    }
                    cout << "\n";
                }

                cout << "\n";
            }

            cout << string(consoleWidth, '-') << "\n";
            if (aiTyping) {
                cout << colorCyan("MediNa AI is thinking | .") << flush;
            } else {
                cout << "Message > " << flush;
            }
        };

        string userQuery;
        renderMessengerUI(false, false);
        while (getline(cin, userQuery)) {
            if (userQuery == "0" || userQuery == "exit") break;

            serverOnline = isOllamaServerOnline();
            chatHistory.push_back(make_pair("USER", userQuery));
            chatTimestamps.push_back(getChatTimestamp());
            string response;
            if (!serverOnline) {
                response = "[OFFLINE] Local Ollama AI server is not running. Please start Ollama on your PC and try again.";
            } else {
                renderMessengerUI(true, false);

                const string spinnerFrames[] = {"| .", "/ ..", "- ...", "\\ ."};
                size_t spinnerFrame = 0;
                auto updateSpinner = [&]() {
                    spinnerFrame = (spinnerFrame + 1) % 4;
                    cout << '\r' << colorCyan("MediNa AI is thinking " + spinnerFrames[spinnerFrame])
                         << string(5 - spinnerFrames[spinnerFrame].size(), ' ') << flush;
                };
#if defined(_WIN32) && defined(__MINGW32__)
                MediNaAiAsyncRequest asyncRequest;
                asyncRequest.chatHistory = chatHistory;
                HANDLE requestThread = reinterpret_cast<HANDLE>(
                    _beginthreadex(nullptr, 0, runMediNaAiAsyncRequest, &asyncRequest, 0, nullptr));
                if (requestThread == nullptr) {
                    response = "[OFFLINE] Local Ollama AI server is not running. Please start Ollama on your PC and try again.";
                } else {
                    DWORD waitResult;
                    do {
                        waitResult = WaitForSingleObject(requestThread, 150);
                        if (waitResult == WAIT_TIMEOUT) updateSpinner();
                    } while (waitResult == WAIT_TIMEOUT);
                    if (waitResult != WAIT_OBJECT_0) {
                        WaitForSingleObject(requestThread, INFINITE);
                    }
                    response = asyncRequest.response;
                    CloseHandle(requestThread);
                }
#else
                std::future<string> responseFuture = std::async(std::launch::async, [chatHistory]() {
                    return askMediNaHealthAI(chatHistory);
                });
                while (responseFuture.wait_for(chrono::milliseconds(150)) != future_status::ready) {
                    updateSpinner();
                }
                response = responseFuture.get();
#endif
                if (response == "[OFFLINE] Local Ollama AI server is not running. Please start Ollama on your PC and try again.") {
                    serverOnline = false;
                }
            }
            chatHistory.push_back(make_pair("AI", response));
            chatTimestamps.push_back(getChatTimestamp());
            saveChatSessionToFile(filePath, title, sessionDateTime, chatHistory, chatTimestamps);
            renderMessengerUI(false, true);
        }
        if (!chatHistory.empty()) {
            cout << colorCyan("\nSaving chat summary...") << flush;
            title = generateSmartChatTitle(chatHistory);
            saveChatSessionToFile(filePath, title, sessionDateTime, chatHistory, chatTimestamps);
        }
    };

    ensureAIChatHistoryDirectory();
    while (true) {
        clearScreen();
        cout << "\n>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>\n";
        cout << colorCyan("      MEDINA AI HEALTH ASSISTANT HUB        ") << "\n";
        cout << "---------------------------------------------\n";
        cout << "1. New Chat\n";
        cout << "2. Chat History\n";
        cout << "0. Back to Main Menu\n";
        cout << "Enter Choice (0-2): ";

        string choiceLine;
        getline(cin, choiceLine);
        int choice = -1;
        try {
            choice = stoi(choiceLine);
        } catch (...) {
            choice = -1;
        }

        if (choice == 0) break;
        if (choice == 1) {
            vector<pair<string, string>> chatHistory;
            vector<string> chatTimestamps;
            string title = "Untitled Chat";
            string sessionDateTime = getChatSessionDateTime();
            string filePath = generateChatFilename();
            runMessengerSession(filePath, title, sessionDateTime, chatHistory, chatTimestamps);
        } else if (choice == 2) {
            ensureAIChatHistoryDirectory();
            struct SavedChat {
                string path;
                string title;
                string dateTime;
            };
            vector<SavedChat> savedChats;
#ifdef _WIN32
            _finddata_t findData;
            intptr_t findHandle = _findfirst("AI Chat History/*.txt", &findData);
            if (findHandle != -1) {
                do {
                    string chatPath = "AI Chat History/" + string(findData.name);
                    ifstream chatFile(chatPath);
                    string title = "Untitled Chat";
                    string dateTime = "";
                    string line;
                    if (getline(chatFile, line) && line.rfind("TITLE: ", 0) == 0) {
                        title = line.substr(7);
                    }
                    if (getline(chatFile, line) && line.rfind("DATETIME: ", 0) == 0) {
                        dateTime = line.substr(10);
                    }
                    savedChats.push_back({chatPath, title, dateTime});
                } while (_findnext(findHandle, &findData) == 0);
                _findclose(findHandle);
            }
#else
            DIR* directory = opendir("AI Chat History");
            if (directory != nullptr) {
                dirent* entry;
                while ((entry = readdir(directory)) != nullptr) {
                    string name = entry->d_name;
                    if (name.size() < 4 || name.substr(name.size() - 4) != ".txt") continue;
                    string chatPath = "AI Chat History/" + name;
                    ifstream chatFile(chatPath);
                    string title = "Untitled Chat";
                    string dateTime = "";
                    string line;
                    if (getline(chatFile, line) && line.rfind("TITLE: ", 0) == 0) {
                        title = line.substr(7);
                    }
                    if (getline(chatFile, line) && line.rfind("DATETIME: ", 0) == 0) {
                        dateTime = line.substr(10);
                    }
                    savedChats.push_back({chatPath, title, dateTime});
                }
                closedir(directory);
            }
#endif
            sort(savedChats.begin(), savedChats.end(), [](const SavedChat& a, const SavedChat& b) {
                return a.path > b.path;
            });

            while (true) {
                clearScreen();
                cout << "\n" << string(25, ' ') << colorCyan("--- SAVED AI CHAT HISTORY ---") << "\n";
                cout << "--------------------------------------------------------------------------------\n";
                for (size_t i = 0; i < savedChats.size(); ++i) {
                    string displayTitle = savedChats[i].title;
                    if (displayTitle.size() > 38) {
                        size_t lastSpace = displayTitle.find_last_of(' ', 38);
                        if (lastSpace != string::npos && lastSpace > 0) displayTitle.erase(lastSpace);
                        else displayTitle = displayTitle.substr(0, 38);
                    }
                    cout << left << setw(5) << (to_string(i + 1) + ".")
                         << left << setw(44) << displayTitle
                         << savedChats[i].dateTime << "\n";
                }
                cout << "--------------------------------------------------------------------------------\n";
                cout << "0. Back\n";
                cout << "Enter Chat Number to Open (0 to Back): ";

                string selectionLine;
                getline(cin, selectionLine);
                int selection = -1;
                try {
                    selection = stoi(selectionLine);
                } catch (...) {
                    selection = -1;
                }
                if (selection == 0) break;
                if (selection > 0 && static_cast<size_t>(selection) <= savedChats.size()) {
                    vector<pair<string, string>> chatHistory;
                    vector<string> chatTimestamps;
                    ifstream chatFile(savedChats[selection - 1].path);
                    string line;
                    string title = savedChats[selection - 1].title;
                    string dateTime = savedChats[selection - 1].dateTime;
                    if (getline(chatFile, line) && line.rfind("TITLE: ", 0) == 0) title = line.substr(7);
                    if (getline(chatFile, line) && line.rfind("DATETIME: ", 0) == 0) dateTime = line.substr(10);
                    while (getline(chatFile, line)) {
                        if (line.rfind("TURN|", 0) != 0) continue;
                        size_t roleEnd = line.find('|', 5);
                        if (roleEnd == string::npos) continue;
                        size_t timestampEnd = line.find('|', roleEnd + 1);
                        if (timestampEnd == string::npos) continue;
                        string role = line.substr(5, roleEnd - 5);
                        string timestamp = line.substr(roleEnd + 1, timestampEnd - roleEnd - 1);
                        string message = unescapeChatMessage(line.substr(timestampEnd + 1));
                        chatHistory.push_back(make_pair(role, message));
                        chatTimestamps.push_back(timestamp);
                    }
                    runMessengerSession(savedChats[selection - 1].path, title,
                                        dateTime, chatHistory, chatTimestamps);
                } else {
                    cout << colorRed("\n[ERROR] Invalid selection!\n");
                    pauseScreen();
                }
            }
        } else {
            cout << colorRed("\n[ERROR] Invalid Input!\n");
            pauseScreen();
        }
    }
}
