#include <list>
#include <vector>
#include <map>
#include <algorithm>
#include <iostream>
#include <string>
#include <fstream>
#include <chrono>
#include <cmath>
#include <climits>
#include <random>

using namespace std;
class chain;
class chain_endpoint;

class tile{
    public:
    int index;
    int num_layers;
    list<int> chains_to_match;
    vector<int> layer_icons;
    tile(int index, vector<int> icons){
        this->index = index;
        num_layers = icons.size();
        layer_icons = icons;
        for (int i = 0; i < num_layers; i++) {
            chains_to_match.push_back(i);
        }
    }
};

class chain{
    public:
    list<tile*> path;
    list<int> layer_match_path;
    pair<chain_endpoint*, chain_endpoint*> ends;
    bool complete_end;
    chain(list<tile*> p){
        path = p;
        ends = {nullptr, nullptr};
        complete_end = false;
    }
};

class chain_endpoint{
    public:
    tile* face_tile;
    chain_endpoint* counterpart;
    chain* tile_chain;
    chain_endpoint(tile* initial_tile, chain_endpoint* counter=nullptr){
        face_tile = initial_tile;
        counterpart = counter;
    }
};
pair<vector<chain*>, vector<map<int,chain_endpoint*>>> merge_chains_trinity(pair<vector<chain*>, vector<map<int,chain_endpoint*>>> half_A_results, pair<vector<chain*>, vector<map<int,chain_endpoint*>>> half_B_results){
    vector<chain*> merged_chains;
    for(chain* A_chains_remaining : half_A_results.first){
        merged_chains.push_back(A_chains_remaining);
    }
    for(chain* B_chains_remaining : half_B_results.first){
        merged_chains.push_back(B_chains_remaining);
    }
    vector<map<int,chain_endpoint*>> merged_endpoints;
    for(int layer = 0; layer < half_A_results.second.size(); layer++){
        for (auto it = half_A_results.second.at(layer).begin(); it !=  half_A_results.second.at(layer).end(); ) {
            int icon = it->first;
            chain_endpoint* tail_end = it->second;
            if(half_B_results.second.at(layer).find(icon) != half_B_results.second.at(layer).end()){
                //MATCH
                chain_endpoint* head_end = tail_end->counterpart;
                chain_endpoint* connecting_end = half_B_results.second.at(layer).find(icon)->second;
                chain_endpoint* new_tail = connecting_end->counterpart;
                //pop the future need to match
                tail_end->face_tile->chains_to_match.remove(layer);
                connecting_end->face_tile->chains_to_match.remove(layer);
                it = half_A_results.second.at(layer).erase(it); 
                half_B_results.second.at(layer).erase(half_B_results.second.at(layer).find(icon));
                //handle cyclic action
                if (head_end == connecting_end){
                    tile* cyclist = head_end->face_tile;
                    tile* unlucky = tail_end->face_tile;
                    head_end->face_tile->chains_to_match.remove(layer);
                    tail_end->face_tile->chains_to_match.remove(layer);
                    head_end->tile_chain->path.push_back(cyclist);
                    head_end->tile_chain->layer_match_path.push_back(layer);
                    tail_end->tile_chain->path.push_front(cyclist);
                    tail_end->tile_chain->layer_match_path.push_front(layer);
                    tail_end->face_tile = cyclist;
                    head_end->tile_chain->ends = {head_end, tail_end};
                    if(unlucky->chains_to_match.size() > 0){
                        chain* singleton = new chain({unlucky});
                        chain_endpoint* singleton_end = new chain_endpoint(unlucky);
                        singleton_end->counterpart = singleton_end;
                        singleton->ends = {singleton_end, singleton_end};
                        singleton_end->tile_chain = singleton;
                        merged_chains.push_back(singleton);
                        for(int lyr : unlucky->chains_to_match){
                            half_A_results.second[lyr][unlucky->layer_icons[lyr]] = singleton_end;
                        }
                    }
                    break;
                }
                
                //Find earliest index for later replacement
                auto host_spot = merged_chains.begin();
                chain_endpoint* true_head = nullptr;
                while(host_spot != merged_chains.end()) {
                    if(true_head == nullptr){
                        if (*host_spot == head_end->tile_chain){
                            true_head = head_end;
                            break;
                        }
                        else if(*host_spot == tail_end->tile_chain){
                            true_head = tail_end;
                            break;
                        } else if (*host_spot == connecting_end->tile_chain){
                            true_head = connecting_end;
                            break;
                        } else if (*host_spot == new_tail->tile_chain) {
                            true_head = new_tail;
                            break;
                        }
                    }
                    host_spot++;
                }
                auto clear_the_way = host_spot;
                clear_the_way++;
                while(clear_the_way != merged_chains.end()) {
                    if(*clear_the_way == head_end->tile_chain ||
                       *clear_the_way == tail_end->tile_chain ||
                       *clear_the_way == connecting_end->tile_chain ||
                       *clear_the_way == new_tail->tile_chain){
                        clear_the_way = merged_chains.erase(clear_the_way);
                    } else {
                        clear_the_way++;
                    }
                }
                //make combined paths
                list<tile*> combined_path = head_end->tile_chain->path;
                list<int> combined_layer_path = head_end->tile_chain->layer_match_path;
                for (auto* t : connecting_end->tile_chain->path) {
                    combined_path.push_back(t);
                }
                combined_layer_path.push_back(layer);
                for (int s : connecting_end->tile_chain->layer_match_path) {
                    combined_layer_path.push_back(s);
                }
                chain* new_chain = new chain(combined_path);
                new_chain->layer_match_path = combined_layer_path;
                new_chain->ends = {head_end, new_tail};
                new_chain->complete_end = head_end->face_tile->chains_to_match.size() == 0;
                head_end->counterpart = new_tail;
                new_tail->counterpart = head_end;

                combined_path.reverse();
                combined_layer_path.reverse();
                chain* back_chain = new chain(combined_path);
                back_chain->layer_match_path = combined_layer_path;
                back_chain->ends = {new_tail, head_end};
                back_chain->complete_end = new_tail->face_tile->chains_to_match.size() == 0;

                if(true_head == head_end || true_head == tail_end){
                    *host_spot = back_chain;
                    //worry about complete
                    if(head_end->tile_chain->complete_end){
                        for(auto movers = host_spot + 1; movers != merged_chains.end(); movers++){
                            if(std::find((*movers)->path.begin(), (*movers)->path.end(), connecting_end->face_tile) != (*movers)->path.end()){
                                chain* to_save = *movers;
                                movers = merged_chains.erase(movers);
                                --movers;
                                host_spot = merged_chains.insert(host_spot, to_save);
                                ++host_spot;
                            }
                        }
                    }
                } else{
                    *host_spot = new_chain;
                    //worry about complete
                    if(new_tail->tile_chain->complete_end){
                        for(auto movers = host_spot + 1; movers != merged_chains.end(); movers++){
                            if(std::find((*movers)->path.begin(), (*movers)->path.end(), connecting_end->face_tile) != (*movers)->path.end()){
                                chain* to_save = *movers;
                                movers = merged_chains.erase(movers);
                                --movers;
                                host_spot = merged_chains.insert(host_spot, to_save);
                                ++host_spot;
                            }
                        }
                    }
                }
                head_end->tile_chain = new_chain;
                new_tail->tile_chain = back_chain;
                if (head_end != tail_end){
                    //Not a single tile
                    //Remake tail end to have no attached chain
                    chain* singleton = new chain({tail_end->face_tile});
                    singleton->ends = {tail_end, tail_end};
                    tail_end->tile_chain = singleton;
                    if(tail_end->face_tile->chains_to_match.size() > 0){
                        merged_chains.push_back(singleton);
                    }
                    tail_end->counterpart = tail_end;
                }
                
                if (new_tail != connecting_end){
                    chain* singleton = new chain({connecting_end->face_tile});
                    singleton->ends = {connecting_end, connecting_end};
                    connecting_end->tile_chain = singleton;
                    if(connecting_end->face_tile->chains_to_match.size() > 0){
                        merged_chains.push_back(singleton);
                    }
                    connecting_end->counterpart = connecting_end;
                }                
            } else {
                ++it;
            }
        }
    }
    for (size_t i = 0; i < half_A_results.second.size(); ++i) {
        std::map<int, chain_endpoint*> combined = half_A_results.second[i];
        combined.insert(half_B_results.second[i].begin(), half_B_results.second[i].end()); // merge contents
        merged_endpoints.push_back(std::move(combined));
    }
    return {merged_chains, merged_endpoints};
}

pair<vector<chain*>, vector<map<int,chain_endpoint*>>> recursive_solve(vector<tile*> game_board){
    if (game_board.size() == 1){
        //Base Case
        tile* face = game_board.at(0);
        vector<chain*> initial_chains;
        vector<map<int,chain_endpoint*>> base_endpoints(face->num_layers);
        chain_endpoint* new_endpoint = new chain_endpoint(face);
        chain* new_chain = new chain({face});
        new_endpoint->counterpart = new_endpoint;
        new_endpoint->tile_chain = new_chain;
        new_chain->ends = pair<chain_endpoint*, chain_endpoint*>(new_endpoint, new_endpoint);
        initial_chains.push_back(new_chain);
        for (int i = 0; i < face->num_layers; i++) {
            base_endpoints.at(i)[face->layer_icons[i]] = new_endpoint;
        }
        pair<vector<chain*>, vector<map<int,chain_endpoint*>>> base_case(initial_chains, base_endpoints);
        return base_case;
    }
    auto middle_tile = game_board.begin() + (game_board.size() / 2);
    vector<tile*> half_A(game_board.begin(),middle_tile);
    vector<tile*> half_B(middle_tile, game_board.end());
    pair<vector<chain*>, vector<map<int,chain_endpoint*>>> half_A_results = recursive_solve(half_A);
    pair<vector<chain*>, vector<map<int,chain_endpoint*>>> half_B_results = recursive_solve(half_B);
    //Merging time
    vector<chain*> merged_chains;
    vector<map<int,chain_endpoint*>> merged_endpoints;
    pair<vector<chain*>, vector<map<int,chain_endpoint*>>> results = merge_chains_trinity(half_A_results, half_B_results);
    return results;
}

list<pair<int,int>> find_valid_chain(vector<tile*> game_board){
    pair<vector<chain*>, vector<map<int,chain_endpoint*>>> results = recursive_solve(game_board);
    list<pair<int,int>> selections;
    for(int i = 0; i < results.first.size(); i++){
        chain current_chain = *results.first.at(i);
        for(int j = 0; j < current_chain.path.size(); j++){
            auto path_iter = current_chain.path.begin();
            advance(path_iter,j);

            int index = (*path_iter)->index;
            int match_layer;
            if(j == current_chain.path.size() - 1){
                match_layer = -1;
            }else{
                auto match_layer_iter = current_chain.layer_match_path.begin();
                advance(match_layer_iter,j);
                match_layer = *match_layer_iter;
            }
            selections.push_back({index, match_layer});
        }
    }
    return selections;
}




int manual_run(int argc, char** argv){
    //Manual labor to test
    vector<tile*> game_board;
    game_board.push_back(new tile(0, {1,1,1}));
    game_board.push_back(new tile(1, {2,2,1}));
    game_board.push_back(new tile(2, {3,0,0}));
    game_board.push_back(new tile(3, {4,1,2}));
    game_board.push_back(new tile(4, {5,1,1}));
    game_board.push_back(new tile(5, {6,0,2}));
    game_board.push_back(new tile(6, {7,0,3}));
    game_board.push_back(new tile(7, {8,3,1}));
    game_board.push_back(new tile(8, {7,1,2}));
    game_board.push_back(new tile(9, {5,0,3}));
    game_board.push_back(new tile(10, {5,4,4}));
    game_board.push_back(new tile(11, {9,2,4}));
    game_board.push_back(new tile(12, {3,3,3}));
    game_board.push_back(new tile(13, {5,2,5}));
    game_board.push_back(new tile(14, {6,2,4}));
    game_board.push_back(new tile(15, {6,1,3}));
    game_board.push_back(new tile(16, {4,3,4}));
    game_board.push_back(new tile(17, {3,3,3}));
    game_board.push_back(new tile(18, {5,2,1}));
    game_board.push_back(new tile(19, {0,3,5}));
    game_board.push_back(new tile(20, {0,1,3}));
    game_board.push_back(new tile(21, {1,0,4}));
    game_board.push_back(new tile(22, {3,1,2}));
    game_board.push_back(new tile(23, {9,2,0}));
    game_board.push_back(new tile(24, {4,2,3}));
    game_board.push_back(new tile(25, {4,3,1}));
    game_board.push_back(new tile(26, {6,2,1}));
    game_board.push_back(new tile(27, {2,0,4}));
    game_board.push_back(new tile(28, {5,4,1}));
    game_board.push_back(new tile(29, {8,1,3}));
    list<pair<int,int>>  result = find_valid_chain(game_board);
    for(pair<int,int> sel: result){
        cout << sel.first << " matching on " << sel.second << endl;
    }
    for(int i = 0; i < game_board.size(); i++){
        delete game_board.at(i);
    }
    return 0;
}

int main(int argc, char** argv){
    try{
        int number_of_tiles = stoi(argv[1]);
        int number_of_layers = stoi(argv[2]);
        vector<vector<int>> tile_layers(number_of_tiles);
        random_device rd;
        mt19937 gen(rd());
        uniform_int_distribution<> dist(0, 9);

        for (int layer = 0; layer < number_of_layers; layer++) {
            vector<int> remaining_indices;
            for (int i = 0; i < number_of_tiles; i++) {
                remaining_indices.push_back(i);
            }
            
            while (remaining_indices.size() >= 2) {
                int random_number = dist(gen);
                uniform_int_distribution<> index_dist1(0, remaining_indices.size() - 1);
                
                int idx1 = index_dist1(gen);
                int tile1 = remaining_indices[idx1];
                remaining_indices.erase(remaining_indices.begin() + idx1);
                
                uniform_int_distribution<> index_dist2(0, remaining_indices.size() - 1);
                int idx2 = index_dist2(gen);
                int tile2 = remaining_indices[idx2];
                remaining_indices.erase(remaining_indices.begin() + idx2);
                
                tile_layers[tile1].push_back(random_number);
                tile_layers[tile2].push_back(random_number);
            }
            
            if (!remaining_indices.empty()) {
                tile_layers[remaining_indices[0]].push_back(dist(gen));
            }
        }
        for(int index = 0; index < min(number_of_tiles,20); index++){
            cout << "Tile " << index << ": ";
            for(int layer_icon : tile_layers[index]){
                cout << layer_icon << " ";
            }
            cout << endl;
        }
        vector<tile*> game_board;
        game_board.reserve(number_of_tiles);
        for (int i = 0; i < number_of_tiles; ++i) {
            game_board.push_back(new tile(i, tile_layers[i]));
        }
        auto start = chrono::high_resolution_clock::now();
        list<pair<int,int>> result = find_valid_chain(game_board);
        auto end = chrono::high_resolution_clock::now();
        int i = 0;
        for(auto iter = result.begin(); iter != result.end() && i != 20; ++iter){
            cout << "Tile " << iter->first << " matching on " << iter->second << endl;
            cout << endl;
            i++;
        }
        auto time = chrono::duration_cast<chrono::microseconds>(end - start).count();
        cout << "Execution time: " << time << " microseconds" << endl;
    }catch(...){
        cout << "Error parsing arguments" << endl;
    }
    return 0;
}