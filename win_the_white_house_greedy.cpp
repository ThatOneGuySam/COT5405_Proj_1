#include <vector>
#include <map>
#include <set>
#include <algorithm>
#include <iostream>
#include <cmath>
#include <string>
#include <fstream>
#include <chrono>
#include <climits>
#include <random>

using namespace std;

class state{
    public:
    int electoral_votes;
    float current_support;
    string name;
    state(string name, int electoral_votes, float current_support){
        this->name = name;
        this->electoral_votes = electoral_votes;
        this->current_support = current_support;
    }
};

vector<state> solve_electorate(int weeks, vector<state> states, float support_increase, float cumulating_rate){
    vector<state> state_path(weeks, state("rest", 0, 0));
    sort(states.begin(), states.end(),
        [](const state &a, const state &b){
            return a.electoral_votes > b.electoral_votes; // descending by electoral votes
    });
    vector<float> support_gathered;
    for(int i = weeks - 1; i >= 0; i--){
        support_gathered.push_back(support_increase * pow(cumulating_rate, i));
    }
    set<pair<float,int>> search_tree;
    for(int i = 0; i < support_gathered.size(); i++) {
        search_tree.insert({support_gathered[i], i});
    }
    for(state curr_state: states){
        float gap_to_majority = 50.0 - curr_state.current_support;
        if(gap_to_majority <= 0){
            continue; // already have majority
        }
        auto tree_it = search_tree.upper_bound({gap_to_majority, INT_MAX});
        if (tree_it != search_tree.end()) {
            int week_index = tree_it->second;
            state_path[week_index] = curr_state;
            search_tree.erase(tree_it);
            if(search_tree.empty()){
                break; // filled all weeks
            }
        }
    }
    return state_path;
}

int manual_run(){
    int weeks = 10;
    float support_increase = 2.0;
    float cumulating_rate = 1.3;
    vector<state> states = {
        state("Alabama", 9, 43.31),
        state("Alaska", 3, 44.4),
        state("Arizona", 11, 40.43),
        state("Arkansas", 6, 42.03),
        state("California", 54, 46.94),
        state("Colorado", 10, 40.52),
        state("Connecticut", 7, 42.43),
        state("Delaware", 3, 44.76),
        state("Florida", 30, 51.66),
        state("Georgia", 16, 52.36),
        state("Hawaii", 4, 40.12),
        state("Idaho", 4, 54.07),
        state("Illinois", 19, 49.9),
        state("Indiana", 11, 44.23),
        state("Iowa", 6, 42.76),
        state("Kansas", 6, 45.83),
        state("Kentucky", 8, 44.2),
        state("Louisiana", 8, 44.79),
        state("Maine", 4, 46.4),
        state("Maryland", 10, 44.48),
        state("Massachusetts", 11, 47.4),
        state("Michigan", 15, 48.82),
        state("Minnesota", 10, 43.84),
        state("Mississippi", 6, 43.31),
        state("Missouri", 10, 45.22),
        state("Montana", 4, 45.87),
        state("Nebraska", 5, 50.7),
        state("Nevada", 6, 44.13),
        state("New Hampshire", 4, 54.05),
        state("New Jersey", 14, 41.51),
        state("New Mexico", 5, 38.94),
        state("New York", 28, 49.5),
        state("North Carolina", 16, 45.42),
        state("North Dakota", 3, 50.75),
        state("Ohio", 17, 46.86),
        state("Oklahoma", 7, 43.14),
        state("Oregon", 8, 39.01),
        state("Pennsylvania", 19, 43.9),
        state("Rhode Island", 4, 48.72),
        state("South Carolina", 9, 48.8),
        state("South Dakota", 3, 43.27),
        state("Tennessee", 11, 43.69),
        state("Texas", 40, 47.81),
        state("Utah", 6, 37.03),
        state("Vermont", 3, 52.81),
        state("Virginia", 13, 46.55),
        state("Washington", 12, 48.3),
        state("West Virginia", 4, 47.97),
        state("Wisconsin", 10, 47.27),
        state("Wyoming", 3, 39.35)
    };
    vector<state> result = solve_electorate(weeks, states, support_increase, cumulating_rate);
    for(int i = 0; i < result.size(); i++){
        cout << "Week " << (i+1) << ": " << result[i].name << " (" << result[i].electoral_votes << " EVs)" << endl;
    }
    return 0;
}

int main(int argc, char** argv){
    try{
        int number_of_states = stoi(argv[1]);
        int number_of_weeks = stoi(argv[2]);
        float support_increase = stof(argv[3]);
        float cumulating_rate = stof(argv[4]);
        vector<state> states;
        random_device rd;
        mt19937 gen(rd());
        normal_distribution<float> ev_dist(25.0, 10.0);
        normal_distribution<float> support_dist(47.0, 6.0);

        for(int i = 0; i < number_of_states; i++) {
            int votes = max(1, (int)round(ev_dist(gen)));
            float support = max(0.0f, min(100.0f, support_dist(gen)));
            states.push_back(state(to_string(i+1), votes, support));
            if(i < 50){
                cout << "Generated State " << i+1 << ": " << votes << " EVs, " << support << "% support" << endl;
            }
        }
        auto start = chrono::high_resolution_clock::now();
        vector<state> result = solve_electorate(number_of_weeks, states, support_increase, cumulating_rate);
        auto end = chrono::high_resolution_clock::now();
        auto time = chrono::duration_cast<chrono::microseconds>(end - start).count();
        cout << "Execution time: " << time << " microseconds" << endl;
        for(int i = 0; i < result.size(); i++){
            cout << "Week " << (i+1) << ": " << result[i].name << " (" << result[i].electoral_votes << " EVs)" << endl;
            if (i == 20)
                break;
        }
    }catch(...){
        cout << "Error parsing arguments" << endl;
    }
    return 0;
}