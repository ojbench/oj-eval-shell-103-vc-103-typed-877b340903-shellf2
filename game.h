#ifndef GAME_H
#define GAME_H

#include <string>

struct Node;
struct GameState;
class Card;
class Pile;

/**
 * Skill card type
 * MULTIPLIER: Increases the score multiplier for the next score card
 * HEAD_BUTT: Moves the card at the bottom (tail) of the discard pile to the top (head) of the draw pile
 */
enum SkillCardType {
    MULTIPLIER,
    HEAD_BUTT,
};

/** 
 * Card base class
 */
class Card {
public:
    explicit Card() = default;
    virtual ~Card() = default;
    virtual void play(GameState& game_state) = 0;
};

/** 
 * Score card class
 */
class ScoreCard: public Card {
private:
    int point_{};

public:
    explicit ScoreCard(int point);
    void play(GameState &game_state) override;
    ~ScoreCard() override = default;
};

/** 
 * Skill card class
 */
class SkillCard: public Card {
private:
    SkillCardType skill_card_type_{};

public:
    explicit SkillCard(SkillCardType skill_card_type);
    void play(GameState &game_state) override;
    ~SkillCard() override = default;
};

/**
 * Power card class
 */
class PowerCard: public Card {
private:
    int plus_count_{};

public:
    explicit PowerCard(int plus_count);
    void play(GameState &game_state) override;
    ~PowerCard() override = default;
};

/** 
 * Linked list node structure
 */
struct Node {
    Card* card{nullptr};
    Node* prev{nullptr};
    Node* next{nullptr};
};

/** 
 * Pile class
 * All three piles (draw pile, discard pile, hand pile) are represented using this class
 */
class Pile {
private:
    int size_;
    Node* head_{nullptr};
    Node* tail_{nullptr};

    void appendNode(Node* node);
    Node* popFrontNode();
    void clear();

public:
    friend void outShuffle(GameState&);
    friend void inShuffle(GameState&);
    friend void oddEvenShuffle(GameState&);
    friend class GameController;

    Pile();
    ~Pile();

    int size() const {
        return size_;
    }

    bool empty() const {
        return size_ == 0;
    }

    void appendCard(Card* card);
    void prependNode(Node* node);
    Node* popBackNode();
};

/**
 * Game state structure
 */
struct GameState {
    Pile hand_{};
    Pile draw_pile_{};
    Pile discard_pile_{};
    long long score_{};
    long long bonus_{};
    int multiplier_{1};
};

void outShuffle(GameState &game_state);
void inShuffle(GameState &game_state);
void oddEvenShuffle(GameState &game_state);

/**
 * Game controller class
 */
class GameController {
private:
    GameState game_state_;
    void (*shuffle_)(GameState&);
public:
    explicit GameController(int mode);

    void draw();
    void play(int card_to_play);
    void finish();
    void shuffle();
    int queryScore();

    int queryDrawPileSize() const {
        return game_state_.draw_pile_.size();
    }

    int queryHandSize() const {
        return game_state_.hand_.size();
    }

    int queryDiscardPileSize() const {
        return game_state_.discard_pile_.size();
    }

    Pile& drawPile() {
        return game_state_.draw_pile_;
    }
};

// ================= Shuffle implementations ===================

void outShuffle(GameState& game_state) {
    if (game_state.discard_pile_.empty()) {
        return;
    }

    if (game_state.draw_pile_.empty()) {
        game_state.draw_pile_.head_ = game_state.discard_pile_.head_;
        game_state.draw_pile_.tail_ = game_state.discard_pile_.tail_;
        game_state.draw_pile_.size_ = game_state.discard_pile_.size_;
    } else {
        game_state.draw_pile_.tail_->next = game_state.discard_pile_.head_;
        game_state.discard_pile_.head_->prev = game_state.draw_pile_.tail_;
        game_state.draw_pile_.tail_ = game_state.discard_pile_.tail_;
        game_state.draw_pile_.size_ += game_state.discard_pile_.size_;
    }

    game_state.discard_pile_.head_ = nullptr;
    game_state.discard_pile_.tail_ = nullptr;
    game_state.discard_pile_.size_ = 0;
}

void inShuffle(GameState& game_state) {
    if (game_state.discard_pile_.empty()) {
        return;
    }

    Node* cur = game_state.discard_pile_.tail_;
    while (cur != nullptr) {
        Node* prev = cur->prev;
        cur->prev = nullptr;
        cur->next = nullptr;
        game_state.draw_pile_.appendNode(cur);
        cur = prev;
    }

    game_state.discard_pile_.head_ = nullptr;
    game_state.discard_pile_.tail_ = nullptr;
    game_state.discard_pile_.size_ = 0;
}

void oddEvenShuffle(GameState& game_state) {
    if (game_state.discard_pile_.empty()) {
        return;
    }

    Node* odd_head = nullptr;
    Node* odd_tail = nullptr;
    Node* even_head = nullptr;
    Node* even_tail = nullptr;
    int idx = 1;

    for (Node* cur = game_state.discard_pile_.head_; cur != nullptr; ) {
        Node* next = cur->next;
        cur->prev = nullptr;
        cur->next = nullptr;
        if (idx % 2 == 1) {
            if (odd_tail == nullptr) {
                odd_head = odd_tail = cur;
            } else {
                odd_tail->next = cur;
                cur->prev = odd_tail;
                odd_tail = cur;
            }
        } else {
            if (even_tail == nullptr) {
                even_head = even_tail = cur;
            } else {
                even_tail->next = cur;
                cur->prev = even_tail;
                even_tail = cur;
            }
        }
        cur = next;
        ++idx;
    }

    int odd_count = game_state.discard_pile_.size_ / 2 + game_state.discard_pile_.size_ % 2;
    int even_count = game_state.discard_pile_.size_ / 2;

    if (odd_head != nullptr) {
        if (game_state.draw_pile_.empty()) {
            game_state.draw_pile_.head_ = odd_head;
            game_state.draw_pile_.tail_ = odd_tail;
        } else {
            game_state.draw_pile_.tail_->next = odd_head;
            odd_head->prev = game_state.draw_pile_.tail_;
            game_state.draw_pile_.tail_ = odd_tail;
        }
        game_state.draw_pile_.size_ += odd_count;
    }

    if (even_head != nullptr) {
        if (game_state.draw_pile_.empty()) {
            game_state.draw_pile_.head_ = even_head;
            game_state.draw_pile_.tail_ = even_tail;
        } else {
            game_state.draw_pile_.tail_->next = even_head;
            even_head->prev = game_state.draw_pile_.tail_;
            game_state.draw_pile_.tail_ = even_tail;
        }
        game_state.draw_pile_.size_ += even_count;
    }

    game_state.discard_pile_.head_ = nullptr;
    game_state.discard_pile_.tail_ = nullptr;
    game_state.discard_pile_.size_ = 0;
}

// ================= Card implementations ===================

ScoreCard::ScoreCard(int point) : point_(point) {}

void ScoreCard::play(GameState &game_state) {
    game_state.score_ += (static_cast<long long>(point_) + game_state.bonus_) * game_state.multiplier_;
    game_state.multiplier_ = 1;
}

SkillCard::SkillCard(SkillCardType skill_card_type) : skill_card_type_(skill_card_type) {}

void SkillCard::play(GameState &game_state) {
    if (skill_card_type_ == SkillCardType::MULTIPLIER) {
        ++game_state.multiplier_;
    } else if (!game_state.discard_pile_.empty()) {
        Node* node = game_state.discard_pile_.popBackNode();
        game_state.draw_pile_.prependNode(node);
    }
}

PowerCard::PowerCard(int plus_count) : plus_count_(plus_count) {}

void PowerCard::play(GameState &game_state) {
    game_state.bonus_ += plus_count_;
}

// ================= Pile implementations ===================

Pile::Pile() : size_(0) {}

Pile::~Pile() {
    clear();
}

void Pile::appendCard(Card* card) {
    appendNode(new Node{card});
}

void Pile::appendNode(Node* node) {
    if (node == nullptr) {
        return;
    }
    node->next = nullptr;
    if (tail_ == nullptr) {
        node->prev = nullptr;
        head_ = tail_ = node;
    } else {
        node->prev = tail_;
        tail_->next = node;
        tail_ = node;
    }
    ++size_;
}

void Pile::prependNode(Node* node) {
    if (node == nullptr) {
        return;
    }
    node->prev = nullptr;
    if (head_ == nullptr) {
        node->next = nullptr;
        head_ = tail_ = node;
    } else {
        node->next = head_;
        head_->prev = node;
        head_ = node;
    }
    ++size_;
}

Node* Pile::popFrontNode() {
    if (head_ == nullptr) {
        return nullptr;
    }
    Node* node = head_;
    head_ = head_->next;
    if (head_ != nullptr) {
        head_->prev = nullptr;
    } else {
        tail_ = nullptr;
    }
    node->prev = nullptr;
    node->next = nullptr;
    --size_;
    return node;
}

Node* Pile::popBackNode() {
    if (tail_ == nullptr) {
        return nullptr;
    }
    Node* node = tail_;
    tail_ = tail_->prev;
    if (tail_ != nullptr) {
        tail_->next = nullptr;
    } else {
        head_ = nullptr;
    }
    node->prev = nullptr;
    node->next = nullptr;
    --size_;
    return node;
}

void Pile::clear() {
    while (head_ != nullptr) {
        Node* node = popFrontNode();
        delete node->card;
        delete node;
    }
}

// ================= Game controller implementations ===================

GameController::GameController(int mode) {
    shuffle_ = outShuffle;
    if (mode == 2) {
        shuffle_ = inShuffle;
    } else if (mode == 3) {
        shuffle_ = oddEvenShuffle;
    }
}

void GameController::draw() {
    for (int i = 0; i < 5; ++i) {
        if (game_state_.draw_pile_.empty()) {
            if (game_state_.discard_pile_.empty()) {
                break;
            }
            shuffle();
            if (game_state_.draw_pile_.empty()) {
                break;
            }
        }
        Node* node = game_state_.draw_pile_.popFrontNode();
        game_state_.hand_.appendNode(node);
    }
}

void GameController::play(int card_to_play) {
    if (card_to_play <= 0 || card_to_play > game_state_.hand_.size_) {
        return;
    }

    Node* node = game_state_.hand_.head_;
    for (int i = 1; i < card_to_play; ++i) {
        node = node->next;
    }

    if (node->prev != nullptr) {
        node->prev->next = node->next;
    } else {
        game_state_.hand_.head_ = node->next;
    }
    if (node->next != nullptr) {
        node->next->prev = node->prev;
    } else {
        game_state_.hand_.tail_ = node->prev;
    }
    node->prev = nullptr;
    node->next = nullptr;
    --game_state_.hand_.size_;

    Card* card = node->card;
    card->play(game_state_);

    if (dynamic_cast<PowerCard*>(card) != nullptr) {
        delete card;
        delete node;
    } else {
        game_state_.discard_pile_.appendNode(node);
    }
}

void GameController::shuffle() {
    shuffle_(game_state_);
}

void GameController::finish() {
    while (!game_state_.hand_.empty()) {
        Node* node = game_state_.hand_.popFrontNode();
        game_state_.discard_pile_.appendNode(node);
    }
}

int GameController::queryScore() {
    return static_cast<int>(game_state_.score_);
}

#endif //GAME_H
