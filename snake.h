#include <iostream>
#include <vector>
#include <chrono>
#include <thread>
#include <stdlib.h>
#include <termios.h>
#include <unistd.h> // for system clear
#include <map>
#include <deque>
#include <algorithm>
#include <fstream>
#include <sstream>
using namespace std;
using std::chrono::system_clock;
using namespace std::this_thread;
char direction='r';

// helper to generate random cell not occupied by snake
pair<int,int> random_cell_excluding(const deque<pair<int,int>> &snake) {
    pair<int,int> p;
    do {
        p = make_pair(rand()%10, rand()%10);
    } while(find(snake.begin(), snake.end(), p) != snake.end());
    return p;
}

// helper function for speed calculation (used in tests)
int compute_new_speed(int foodsEaten, int currentSpeed) {
    if(foodsEaten%10==0 && currentSpeed>100) {
        return currentSpeed - 50;
    }
    return currentSpeed;
}

// High score management functions
const string HIGH_SCORES_FILE = "high_scores.txt";
const int MAX_HIGH_SCORES = 10;

vector<int> load_high_scores() {
    vector<int> scores;
    ifstream file(HIGH_SCORES_FILE);
    if (file.is_open()) {
        string line;
        while (getline(file, line) && scores.size() < MAX_HIGH_SCORES) {
            istringstream iss(line);
            int score;
            if (iss >> score) {
                scores.push_back(score);
            }
        }
        file.close();
        // Ensure scores are sorted in descending order (highest first)
        sort(scores.begin(), scores.end(), greater<int>());
    }
    return scores;
}

void save_high_scores(const vector<int>& scores) {
    ofstream file(HIGH_SCORES_FILE);
    if (file.is_open()) {
        for (int score : scores) {
            file << score << endl;
        }
        file.close();
    }
}

bool is_high_score(int score, const vector<int>& high_scores) {
    // Scores are stored in descending order (highest first)
    // So the last element is the lowest score
    return high_scores.size() < MAX_HIGH_SCORES || score > high_scores.back();
}

vector<int> update_high_scores(int new_score) {
    vector<int> scores = load_high_scores();
    
    if (is_high_score(new_score, scores)) {
        scores.push_back(new_score);
        sort(scores.begin(), scores.end(), greater<int>());
        
        if (scores.size() > MAX_HIGH_SCORES) {
            scores.resize(MAX_HIGH_SCORES);
        }
        
        save_high_scores(scores);
    }
    
    return scores;
}

void display_high_scores() {
    vector<int> scores = load_high_scores();
    cout << "\nTop 10 High Scores:\n";
    
    if (scores.empty()) {
        cout << "No high scores yet.\n";
    } else {
        for (size_t i = 0; i < scores.size(); i++) {
            cout << (i + 1) << ". " << scores[i] << "\n";
        }
    }
    cout << "\n";
}


void input_handler(){
    // change terminal settings
    struct termios oldt, newt;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    // turn off canonical mode and echo
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    map<char, char> keymap = {{'d', 'r'}, {'a', 'l'}, {'w', 'u'}, {'s', 'd'}, {'q', 'q'}};
    while (true) {
        char input = getchar();
        if (keymap.find(input) != keymap.end()) {
            // This now correctly modifies the single, shared 'direction' variable
            direction = keymap[input];
        }else if (input == 'q'){
            exit(0);
        }
    }
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
}


void render_game(int size, deque<pair<int, int>> &snake, 
                 pair<int, int> food, pair<int,int> poison, int score){
    for(size_t i=0;i<size;i++){
        for(size_t j=0;j<size;j++){
            if (i == food.first && j == food.second){
                cout << "🍎"; // normal food
            } else if (i == poison.first && j == poison.second){
                cout << "💀"; // poison
            } else if (find(snake.begin(), snake.end(), make_pair(int(i), int(j))) != snake.end()) {
                cout << "🐍";
            } else {
                cout << "⬜";
            }
        }
        cout << endl;
    }
    cout << "Length: " << snake.size() << " | Score: " << score << endl;
}

pair<int,int> get_next_head(pair<int,int> current, char direction){
    pair<int, int> next; 
    if(direction =='r'){
        next = make_pair(current.first,(current.second+1) % 10);
    }else if (direction=='l')
    {
        next = make_pair(current.first, current.second==0?9:current.second-1);
    }else if(direction =='d'){
            next = make_pair((current.first+1)%10,current.second);
        }else if (direction=='u'){
            next = make_pair(current.first==0?9:current.first-1, current.second);
        }
    return next;
    
}



void game_play(){
    system("clear");
    
    deque<pair<int, int>> snake;
    snake.push_back(make_pair(0,0));

    pair<int, int> food = random_cell_excluding(snake);
    pair<int, int> poison = random_cell_excluding(snake);

    int score=0;
    int steps=0;
    int foodsEaten=0;
    int speedMs=500; // initial speed in ms

    for(pair<int, int> head=make_pair(0,1);; head = get_next_head(head, direction)){
        cout << "\033[H";

        // self collision
        if (find(snake.begin(), snake.end(), head) != snake.end()) {
            system("clear");
            cout << "Game Over - You hit yourself!\nFinal Score: " << score << endl;
            
            // Update and display high scores
            update_high_scores(score);
            display_high_scores();
            exit(0);
        }

        // poison collision
        if (head.first == poison.first && head.second == poison.second){
            system("clear");
            cout << "Game Over - You ate poison!\nFinal Score: " << score << endl;
            
            // Update and display high scores
            update_high_scores(score);
            display_high_scores();
            exit(0);
        }

        // normal food
        if (head.first == food.first && head.second == food.second) {
            // grow snake
            snake.push_back(head); 
            score +=10;
            foodsEaten++;

            // speed up every 10 foods eaten
            if(foodsEaten%10==0 && speedMs>100) speedMs -= 50;

            // new food not on snake
            food = random_cell_excluding(snake);
        } else {
            // move snake
            snake.push_back(head);
            snake.pop_front();
        }

        // move poison every few steps
        steps++;
        if (steps % 10 == 0){ 
            poison = random_cell_excluding(snake);
        }

        render_game(10, snake, food, poison, score);
        sleep_for(std::chrono::milliseconds(speedMs));
    }
}
