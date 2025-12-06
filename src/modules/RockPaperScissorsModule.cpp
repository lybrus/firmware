#include "RockPaperScissorsModule.h"
#include "MeshService.h"
#include "NodeDB.h"
#include "Router.h"
#include "configuration.h"
#include "main.h"

#include <cstring>
#include <cstdlib>

RockPaperScissorsModule *rockPaperScissorsModule;

// Command prefix
static const char *RPS_COMMAND = "!rps ";
static const size_t RPS_COMMAND_LEN = 5;

ProcessMessage RockPaperScissorsModule::handleReceived(const meshtastic_MeshPacket &mp)
{
    auto &p = mp.decoded;
    
    // Check if this is a text message
    if (p.portnum != meshtastic_PortNum_TEXT_MESSAGE_APP)
        return ProcessMessage::CONTINUE;
    
    // Get the message text
    const char *message = (const char *)p.payload.bytes;
    size_t len = p.payload.size;
    
    // Check if message starts with "!rps "
    if (len < RPS_COMMAND_LEN + 1)
        return ProcessMessage::CONTINUE;
    
    // Case-insensitive prefix check
    bool isRpsCommand = true;
    for (size_t i = 0; i < RPS_COMMAND_LEN; i++) {
        if (tolower(message[i]) != RPS_COMMAND[i]) {
            isRpsCommand = false;
            break;
        }
    }
    
    if (!isRpsCommand)
        return ProcessMessage::CONTINUE;
    
    // Parse player's choice
    const char *choiceStr = message + RPS_COMMAND_LEN;
    Choice playerChoice = parsePlayerChoice(choiceStr);
    
    if (playerChoice == INVALID) {
        // Send help message
        meshtastic_MeshPacket *reply = router->allocForSending();
        reply->to = mp.from;
        reply->decoded.portnum = meshtastic_PortNum_TEXT_MESSAGE_APP;
        
        const char *helpMsg = "🎮 RPS Game!\nUse: !rps rock|paper|scissors\nOr: !rps r|p|s\nRU: !rps камень|бумага|ножницы";
        reply->decoded.payload.size = strlen(helpMsg);
        memcpy(reply->decoded.payload.bytes, helpMsg, reply->decoded.payload.size);
        
        service->sendToMesh(reply);
        return ProcessMessage::STOP;
    }
    
    // Generate computer's choice
    Choice computerChoice = getRandomChoice();
    
    // Determine winner
    Result result = determineWinner(playerChoice, computerChoice);
    
    // Send reply
    sendReply(mp.from, playerChoice, computerChoice, result);
    
    LOG_INFO("RPS Game: Player=%s, Computer=%s, Result=%s", 
             choiceToString(playerChoice), 
             choiceToString(computerChoice), 
             resultToString(result));
    
    return ProcessMessage::STOP;
}

RockPaperScissorsModule::Choice RockPaperScissorsModule::parsePlayerChoice(const char *message)
{
    // Skip leading whitespace
    while (*message == ' ') message++;
    
    // English full words
    if (strncasecmp(message, "rock", 4) == 0) return ROCK;
    if (strncasecmp(message, "paper", 5) == 0) return PAPER;
    if (strncasecmp(message, "scissors", 8) == 0) return SCISSORS;
    
    // Short forms
    if (tolower(message[0]) == 'r' && (message[1] == '\0' || message[1] == ' ')) return ROCK;
    if (tolower(message[0]) == 'p' && (message[1] == '\0' || message[1] == ' ')) return PAPER;
    if (tolower(message[0]) == 's' && (message[1] == '\0' || message[1] == ' ')) return SCISSORS;
    
    // Russian (UTF-8)
    // камень (stone), бумага (paper), ножницы (scissors)
    if (strstr(message, "камень") || strstr(message, "Камень")) return ROCK;
    if (strstr(message, "бумага") || strstr(message, "Бумага")) return PAPER;
    if (strstr(message, "ножницы") || strstr(message, "Ножницы")) return SCISSORS;
    
    // Short Russian: к, б, н
    if ((unsigned char)message[0] == 0xD0) {
        unsigned char second = (unsigned char)message[1];
        // к (0xBA) or К (0x9A)
        if (second == 0xBA || second == 0x9A) return ROCK;
        // б (0xB1) or Б (0x91)  
        if (second == 0xB1 || second == 0x91) return PAPER;
        // н (0xBD) or Н (0x9D)
        if (second == 0xBD || second == 0x9D) return SCISSORS;
    }
    
    return INVALID;
}

RockPaperScissorsModule::Choice RockPaperScissorsModule::getRandomChoice()
{
    // Use millis() as additional entropy
    uint32_t seed = millis() ^ (uint32_t)random();
    return static_cast<Choice>(seed % 3);
}

RockPaperScissorsModule::Result RockPaperScissorsModule::determineWinner(Choice player, Choice computer)
{
    if (player == computer) return DRAW;
    
    // Rock beats Scissors, Scissors beats Paper, Paper beats Rock
    if ((player == ROCK && computer == SCISSORS) ||
        (player == SCISSORS && computer == PAPER) ||
        (player == PAPER && computer == ROCK)) {
        return WIN;
    }
    
    return LOSE;
}

void RockPaperScissorsModule::sendReply(NodeNum to, Choice playerChoice, Choice computerChoice, Result result)
{
    meshtastic_MeshPacket *reply = router->allocForSending();
    // If from is 0 (API client), broadcast the response; otherwise reply directly
    reply->to = (to == 0) ? NODENUM_BROADCAST : to;
    reply->decoded.portnum = meshtastic_PortNum_TEXT_MESSAGE_APP;
    
    char replyMsg[160];
    
    const char *resultEmoji;
    const char *resultText;
    
    switch (result) {
        case WIN:
            resultEmoji = "🎉";
            resultText = "You WIN!";
            break;
        case LOSE:
            resultEmoji = "😢";
            resultText = "You LOSE!";
            break;
        case DRAW:
            resultEmoji = "🤝";
            resultText = "DRAW!";
            break;
    }
    
    snprintf(replyMsg, sizeof(replyMsg), 
             "🎮 RPS\nYou: %s %s\nMe: %s %s\n%s %s",
             choiceToEmoji(playerChoice), choiceToString(playerChoice),
             choiceToEmoji(computerChoice), choiceToString(computerChoice),
             resultEmoji, resultText);
    
    reply->decoded.payload.size = strlen(replyMsg);
    memcpy(reply->decoded.payload.bytes, replyMsg, reply->decoded.payload.size);
    
    service->sendToMesh(reply);
}

const char* RockPaperScissorsModule::choiceToString(Choice c)
{
    switch (c) {
        case ROCK: return "Rock";
        case PAPER: return "Paper";
        case SCISSORS: return "Scissors";
        default: return "???";
    }
}

const char* RockPaperScissorsModule::choiceToEmoji(Choice c)
{
    switch (c) {
        case ROCK: return "🪨";
        case PAPER: return "📄";
        case SCISSORS: return "✂️";
        default: return "❓";
    }
}

const char* RockPaperScissorsModule::resultToString(Result r)
{
    switch (r) {
        case WIN: return "Player wins";
        case LOSE: return "Computer wins";
        case DRAW: return "Draw";
        default: return "Unknown";
    }
}

