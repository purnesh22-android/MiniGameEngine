// mini_asteroid_engine.cpp
// A minimal single-file "engine" and an Asteroid Shooter demo using SDL2 and SDL_image.
// Requires SDL2 and SDL2_image. Images are expected in the assets/ folder next to the executable.

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include <memory>
#include <random>
#include <algorithm>
#include <cstdlib>
#include <ctime>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// --- CONFIG ---
const int WINDOW_W = 1024;
const int WINDOW_H = 1024;
const char* BACKGROUND_PNG = "assets/background.png"; // background
const char* ASTEROID_PNG   = "assets/asteroid.png"; // asteroid
const char* SHIP_PNG       = "assets/ship.png"; // ship

// Utility
struct Vec { float x, y; Vec(float a=0,float b=0):x(a),y(b){}; Vec operator+(const Vec&o)const{return Vec(x+o.x,y+o.y);} Vec&operator+=(const Vec&o){x+=o.x;y+=o.y;return *this;} Vec operator-(const Vec&o)const{return Vec(x-o.x,y-o.y);} Vec operator*(float s)const{return Vec(x*s,y*s);} };
float clampf(float v,float a,float b){ if(v<a) return a; if(v>b) return b; return v; }

// --- Simple Resource / Renderer wrapper ---
struct Texture { SDL_Texture* tex = nullptr; int w=0,h=0; ~Texture(){ if(tex) SDL_DestroyTexture(tex); } };

struct Engine {
    SDL_Window* win = nullptr;
    SDL_Renderer* ren = nullptr;
    bool running = false;
    Engine(){}
    ~Engine(){ shutdown(); }
    bool init(const char* title, int w, int h){
        if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER) != 0){ printf("SDL_Init error: %s\n", SDL_GetError()); return false; }
        int imgFlags = IMG_INIT_PNG;
        if(!(IMG_Init(imgFlags) & imgFlags)){ printf("IMG_Init error: %s\n", IMG_GetError()); return false; }
        win = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, 0);
        if(!win){ printf("CreateWindow error: %s\n", SDL_GetError()); return false; }
        ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
        if(!ren){ printf("CreateRenderer error: %s\n", SDL_GetError()); return false; }
        running = true;
        return true;
    }
    void shutdown(){
        if(ren) SDL_DestroyRenderer(ren); ren=nullptr;
        if(win) SDL_DestroyWindow(win); win=nullptr;
        IMG_Quit(); SDL_Quit();
    }
    std::unique_ptr<Texture> loadTexture(const char* path){
        // Look for assets next to the executable, so the game runs from any directory.
        char* base = SDL_GetBasePath();
        std::string full = std::string(base ? base : "") + path;
        SDL_free(base);
        SDL_Surface* surf = IMG_Load(full.c_str());
        if(!surf){ printf("IMG_Load %s failed: %s\n", path, IMG_GetError()); return nullptr; }
        SDL_Texture* t = SDL_CreateTextureFromSurface(ren, surf);
        if(!t){ printf("CreateTextureFromSurface: %s\n", SDL_GetError()); SDL_FreeSurface(surf); return nullptr; }
        auto tex = std::make_unique<Texture>();
        tex->tex = t; tex->w = surf->w; tex->h = surf->h;
        SDL_FreeSurface(surf);
        return tex;
    }
    void clear(){ SDL_SetRenderDrawColor(ren, 8, 12, 30, 255); SDL_RenderClear(ren); }
    void present(){ SDL_RenderPresent(ren); }
    void drawTexture(Texture* t, float x, float y, float angle=0.0f, float sx=1.0f, float sy=1.0f){
        if(!t || !t->tex) return;
        SDL_Rect dst{ (int)std::round(x - (t->w * sx)/2.0f), (int)std::round(y - (t->h * sy)/2.0f), (int)std::round(t->w * sx), (int)std::round(t->h * sy) };
        SDL_RenderCopyEx(ren, t->tex, nullptr, &dst, angle, nullptr, SDL_FLIP_NONE);
    }
    void drawTextureRect(Texture* t, SDL_Rect src, float x, float y, float angle=0.0f, float sx=1.0f, float sy=1.0f){
        if(!t || !t->tex) return;
        SDL_Rect dst{ (int)std::round(x - (src.w * sx)/2.0f), (int)std::round(y - (src.h * sy)/2.0f), (int)std::round(src.w * sx), (int)std::round(src.h * sy) };
        SDL_RenderCopyEx(ren, t->tex, &src, &dst, angle, nullptr, SDL_FLIP_NONE);
    }
} engine;

// --- Game objects ---
struct Entity {
    Vec pos;
    Vec vel;
    float angle = 0;
    float radius = 16;
    bool dead = false;
    virtual void update(float dt){}
    virtual void render(){}
    virtual ~Entity(){}
};

struct Bullet: public Entity {
    float lifespan = 2.0f;
    Bullet(const Vec&p,const Vec&v){ pos=p; vel=v; radius=4; }
    void update(float dt) override{
        pos += vel*dt;
        lifespan -= dt; if(lifespan<=0) dead=true;
        if(pos.x<0) pos.x += WINDOW_W; if(pos.x>WINDOW_W) pos.x -= WINDOW_W;
        if(pos.y<0) pos.y += WINDOW_H; if(pos.y>WINDOW_H) pos.y -= WINDOW_H;
    }
    void render() override{
        SDL_Rect dot{ (int)pos.x - 3, (int)pos.y - 3, 6, 6 };
        SDL_SetRenderDrawColor(engine.ren, 255, 210, 90, 255);
        SDL_RenderFillRect(engine.ren, &dot);
    }
};

struct Asteroid: public Entity {
    float rotSpeed = 0;
    int size = 2; // 0=small,1=med,2=big
    std::unique_ptr<Texture>* tex;
    Asteroid(const Vec&p,const Vec&v,int s,std::unique_ptr<Texture>*t):tex(t){ pos=p; vel=v; size=s; radius = 16 * (s+1); angle = (float)(rand()%360); rotSpeed = (rand()%100-50)/50.0f; }
    void update(float dt) override{
        pos += vel*dt;
        angle += rotSpeed*dt*40.0f;
        if(pos.x< -radius) pos.x += WINDOW_W + radius*2; if(pos.x>WINDOW_W + radius) pos.x -= WINDOW_W + radius*2;
        if(pos.y< -radius) pos.y += WINDOW_H + radius*2; if(pos.y>WINDOW_H + radius) pos.y -= WINDOW_H + radius*2;
    }
    void render() override{
        if(!tex || !(*tex)) return;
        float scale = radius * 2.3f / (*tex)->w; // match the hitbox
        engine.drawTexture((*tex).get(), pos.x, pos.y, angle, scale, scale);
    }
};

struct Player: public Entity {
    std::unique_ptr<Texture>* shipTex;
    float thrust = 0;
    float shootCooldown = 0;
    Player(std::unique_ptr<Texture>*s):shipTex(s){ pos = Vec(WINDOW_W/2, WINDOW_H/2); radius=20; }
    void update(float dt) override{
        pos += vel*dt;
        vel = vel * (1.0f - clampf(dt*1.5f, 0.0f, 1.0f));
        if(pos.x < 0) pos.x += WINDOW_W; if(pos.x > WINDOW_W) pos.x -= WINDOW_W;
        if(pos.y < 0) pos.y += WINDOW_H; if(pos.y > WINDOW_H) pos.y -= WINDOW_H;
        if(shootCooldown>0) shootCooldown -= dt;
    }
    void render() override{
        if(shipTex && (*shipTex)) {
            float scale = 80.0f / (*shipTex)->w;
            engine.drawTexture((*shipTex).get(), pos.x, pos.y, angle + 90.0f, scale, scale); // art points up
        }
    }
    bool canShoot(){ return shootCooldown <= 0.0f; }
    std::unique_ptr<Bullet> shoot(){
        float rad = angle * M_PI / 180.0f;
        Vec dir(std::cos(rad), std::sin(rad));
        Vec bpos = pos + dir * (radius + 8);
        Vec bvel = vel + dir * 400.0f;
        shootCooldown = 0.18f;
        return std::make_unique<Bullet>(bpos, bvel);
    }
};

// Simple collision check
bool circleCollision(const Entity* a, const Entity* b){
    float dx = a->pos.x - b->pos.x; float dy = a->pos.y - b->pos.y;
    float r = a->radius + b->radius;
    return (dx*dx + dy*dy) <= (r*r);
}

// --- Game ---
struct Game {
    std::unique_ptr<Texture> background;
    std::unique_ptr<Texture> asteroidTex;
    std::unique_ptr<Texture> shipTex;

    std::unique_ptr<Player> player;
    std::vector<std::unique_ptr<Entity>> entities;

    bool left=false,right=false,thrust=false,shoot=false;
    float spawnTimer = 0;
    std::mt19937 rng{ std::random_device{}() };

    Game(){}
    bool init(){
        background = engine.loadTexture(BACKGROUND_PNG);
        asteroidTex = engine.loadTexture(ASTEROID_PNG);
        shipTex = engine.loadTexture(SHIP_PNG);
        if(!background || !asteroidTex || !shipTex){ printf("Failed to load one or more textures.\n"); return false; }
        player = std::make_unique<Player>(&shipTex);
        for(int i=0;i<6;i++) spawnAsteroid(2);
        return true;
    }
    void spawnAsteroid(int size){
        std::uniform_real_distribution<float> wx(0, WINDOW_W), wy(0, WINDOW_H), spd(20,120), ang(0, 2*M_PI);
        Vec p(wx(rng), wy(rng));
        float dx = p.x - player->pos.x; float dy = p.y - player->pos.y;
        if(dx*dx + dy*dy < 200*200){ p.x = fmod(p.x + 300.0f, WINDOW_W); p.y = fmod(p.y + 300.0f, WINDOW_H); }
        float a = ang(rng);
        Vec v(std::cos(a), std::sin(a));
        float s = spd(rng);
        spawnAsteroidAt(p, v*s, size);
    }
    void spawnAsteroidAt(const Vec&p,const Vec&v,int size){
        entities.push_back(std::make_unique<Asteroid>(p,v,size,&asteroidTex));
    }
    void splitAsteroid(Asteroid* a){
        int newSize = a->size - 1;
        if(newSize < 0) return;
        for(int i=0;i<2;i++){
            Vec dir((float)(cos((i*1.0f + (rand()%100)/100.0f)*2.0f)), (float)(sin((i*1.0f + (rand()%100)/100.0f)*2.0f)));
            Vec vel = a->vel + dir * (float)(50 + rand()%120);
            spawnAsteroidAt(a->pos + dir*10.0f, vel, newSize);
        }
    }

    void handleInput(const SDL_Event& e){
        if(e.type==SDL_KEYDOWN){
            if(e.key.keysym.sym==SDLK_ESCAPE) engine.running=false;
            if(e.key.keysym.sym==SDLK_a) left=true;
            if(e.key.keysym.sym==SDLK_d) right=true;
            if(e.key.keysym.sym==SDLK_w) thrust=true;
            if(e.key.keysym.sym==SDLK_SPACE) shoot=true;
        }
        if(e.type==SDL_KEYUP){
            if(e.key.keysym.sym==SDLK_a) left=false;
            if(e.key.keysym.sym==SDLK_d) right=false;
            if(e.key.keysym.sym==SDLK_w) thrust=false;
            if(e.key.keysym.sym==SDLK_SPACE) shoot=false;
        }
    }

    void update(float dt){
        if(left) player->angle -= 180.0f * dt;
        if(right) player->angle += 180.0f * dt;
        if(thrust){ float rad = player->angle * M_PI/180.0f; Vec dir(std::cos(rad), std::sin(rad)); player->vel += dir * (300.0f * dt); }
        if(shoot && player->canShoot()){ entities.push_back(player->shoot()); }
        player->update(dt);
        for(auto &e : entities) e->update(dt);
        // splitAsteroid() grows `entities`, so loop by index over the original items only.
        const size_t count = entities.size();
        for(size_t i=0;i<count;i++){
            if(entities[i]->dead) continue;
            Asteroid* a = dynamic_cast<Asteroid*>(entities[i].get());
            if(!a) continue;
            if(circleCollision(a, player.get())){
                player->pos = Vec(WINDOW_W/2, WINDOW_H/2); player->vel=Vec(); player->angle=0;
            }
            for(size_t j=0;j<count;j++){
                if(entities[j]->dead) continue;
                Bullet* bl = dynamic_cast<Bullet*>(entities[j].get());
                if(!bl) continue;
                if(circleCollision(a, bl)){
                    bl->dead = true; a->dead = true;
                    splitAsteroid(a);
                    break; // this asteroid is gone
                }
            }
        }
        entities.erase(std::remove_if(entities.begin(), entities.end(), [](const std::unique_ptr<Entity>& e){ return e->dead; }), entities.end());
        spawnTimer -= dt; if(spawnTimer<=0){ spawnTimer = 2.0f; if(entities.size() < 30) spawnAsteroid(2); }
    }

    void render(){
        if(background) engine.drawTexture(background.get(), WINDOW_W/2.0f, WINDOW_H/2.0f, 0.0f, (float)WINDOW_W / background->w, (float)WINDOW_H / background->h);
        for(auto &e : entities) e->render();
        player->render();
    }
} game;

int main(int argc, char** argv){
    std::srand((unsigned)std::time(nullptr));
    if(!engine.init("Mini Asteroid Shooter", WINDOW_W, WINDOW_H)) return -1;
    if(!game.init()){
        printf("Game init failed.\n"); return -1;
    }
    Uint64 prev = SDL_GetPerformanceCounter();
    const double invFreq = 1.0 / (double)SDL_GetPerformanceFrequency();
    SDL_Event e;
    while(engine.running){
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_QUIT) engine.running=false;
            game.handleInput(e);
        }
        Uint64 now = SDL_GetPerformanceCounter();
        double dt = (now - prev) * invFreq; if(dt>0.05) dt=0.05; prev = now;
        game.update((float)dt);
        engine.clear();
        game.render();
        engine.present();
    }
    return 0;
}

