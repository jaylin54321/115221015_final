#pragma once
#include "game_lib.h"
#include <stdlib.h>

using namespace System;
using namespace System::Drawing;
using namespace System::Drawing::Drawing2D;
using namespace System::Diagnostics;
using namespace System::Windows::Forms;

namespace CppCLRWinformsProjekt {

public ref class Form1 : public Form {
private:
    Game* game;
    Timer^ timer1;
    Stopwatch^ clock;
    long long lastMs;
    long long accumulated;
    bool paused;
    int moveKeys;
    bool interactHeld;
    double animationTime;
    double walkTime;
    double walkAmount;
    bool faceRight;
    int panItem;
    int blenderItem;
    float scale, offsetX, offsetY;
    System::Drawing::Font^ body;
    System::Drawing::Font^ small;
    System::Drawing::Font^ tiny;
    System::Drawing::Font^ heading;
    System::Drawing::Font^ big;

    Color paper, ink, green, darkGreen, pale, gold, red, muted;
public:
    Form1(void) {
        game = (Game*)malloc(sizeof(Game));
        if (!game) throw gcnew OutOfMemoryException();
        game_init(game, DEFAULT_GOAL, (unsigned int)Environment::TickCount);
        InitializeComponent();
        clock = Stopwatch::StartNew();
        lastMs = 0; accumulated = 0; paused = false;
        animationTime = 0;
        walkTime = 0;
        walkAmount = 0;
        faceRight = true;
        moveKeys = 0; interactHeld = false;
        timer1->Start();
        panItem = Pork;
        blenderItem = Watermelon;
    }
protected:
    ~Form1() {
        if (timer1 != nullptr) { timer1->Stop(); delete timer1; }
        delete body; delete small; delete tiny; delete heading; delete big;
        this->!Form1();
    }
    !Form1() { free(game); game = nullptr; }

private:
    void InitializeComponent() {
        this->Text = L"餐廳經營遊戲";
        this->ClientSize = System::Drawing::Size(1280,800);
        this->MinimumSize = System::Drawing::Size(1024,680);
        this->StartPosition = FormStartPosition::CenterScreen;
        this->DoubleBuffered = true;
        this->ResizeRedraw = true;
        this->KeyPreview = true;
        this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::None;
        this->BackColor = Color::FromArgb(246,241,228);
        paper = Color::FromArgb(246,241,228);
        ink = Color::FromArgb(40,48,40);
        green = Color::FromArgb(85,132,95);
        darkGreen = Color::FromArgb(42,76,57);
        pale = Color::FromArgb(226,237,218);
        gold = Color::FromArgb(235,185,89);
        red = Color::FromArgb(183,65,58);
        muted = Color::FromArgb(112,112,102);
        body = gcnew System::Drawing::Font(
            "Microsoft JhengHei UI", 12, FontStyle::Regular, GraphicsUnit::Pixel);
        small = gcnew System::Drawing::Font(
            "Microsoft JhengHei UI", 11, FontStyle::Bold, GraphicsUnit::Pixel);
        tiny = gcnew System::Drawing::Font(
            "Microsoft JhengHei UI", 10, FontStyle::Regular, GraphicsUnit::Pixel);
        heading = gcnew System::Drawing::Font(
            "Microsoft JhengHei UI", 18, FontStyle::Bold, GraphicsUnit::Pixel);
        big = gcnew System::Drawing::Font(
            "Microsoft JhengHei UI", 28, FontStyle::Bold, GraphicsUnit::Pixel);
        timer1 = gcnew Timer();
        this->timer1->Interval = 16;
        timer1->Tick += gcnew EventHandler(this,&Form1::timer1_Tick);
        this->MouseDown += gcnew MouseEventHandler(this,&Form1::mouseDown);
        this->KeyDown += gcnew KeyEventHandler(this,&Form1::keyDown);
        this->KeyUp += gcnew KeyEventHandler(this, &Form1::keyUp);
        this->Deactivate += gcnew EventHandler(this, &Form1::clearKeys);
    }
    String^ num(int n) { return Convert::ToString(n); }
    String^ money(double n) { return String::Format(System::Globalization::CultureInfo::InvariantCulture,"${0:0.##}",n); }
    String^ utf8Text(const char* s)
    {
        int len = 0;

        while (s[len] != '\0')
            len++;

        array<System::Byte>^ bytes =
            gcnew array<System::Byte>(len);

        for (int i = 0; i < len; i++)
            bytes[i] = (unsigned char)s[i];

        return System::Text::Encoding::UTF8->GetString(bytes);
    }

    String^ name(int i)
    {
        return utf8Text(game_item_name(i));
    }
    String^ timeText(int seconds) { return String::Format("{0:D2}:{1:D2}",seconds/60,seconds%60); }
    void fill(Graphics^ g, Color c, int x,int y,int w,int h) {
        SolidBrush^ b = gcnew SolidBrush(c); g->FillRectangle(b,x,y,w,h); delete b;
    }
    void ellipse(Graphics^ g, Color c, int x,int y,int w,int h) {
        SolidBrush^ b = gcnew SolidBrush(c); g->FillEllipse(b,x,y,w,h); delete b;
    }
    void border(Graphics^ g, Color c,int x,int y,int w,int h) {
        Pen^ p = gcnew Pen(c,1); g->DrawRectangle(p,x,y,w,h); delete p;
    }
    void line(Graphics^ g, Color c,int x,int y,int x2,int y2,int thickness) {
        Pen^ p = gcnew Pen(c,(float)thickness); g->DrawLine(p,x,y,x2,y2); delete p;
    }
    void label(Graphics^ g, String^ s, System::Drawing::Font^ f, Color c, int x, int y) {
        SolidBrush^ b=gcnew SolidBrush(c); g->DrawString(s,f,b,(float)x,(float)y); delete b;
    }
    void button(Graphics^ g,String^ s,int x,int y,int w,int h,bool active) {
        fill(g,active?darkGreen:Color::FromArgb(198,202,190),x,y,w,h);
        label(g,s,small,active?Color::White:ink,x+8,y+(h-15)/2);
    }
    void panel(Graphics^ g,int x,int y,int w,int h,String^ header,String^ sub) {
        fill(g,Color::White,x,y,w,h);
        border(g,Color::FromArgb(215,214,199),x,y,w,h);
        label(g,header,heading,darkGreen,x+14,y+11);
        label(g,sub,tiny,muted,x+14,y+37);
    }
    void calcScale() {
        scale=Math::Min(ClientSize.Width/1280.0f,ClientSize.Height/800.0f);
        offsetX=(ClientSize.Width-1280*scale)/2;
        offsetY=(ClientSize.Height-800*scale)/2;
    }
    void drawAnimal(Graphics^ g,bool pig,int x,int y,bool adult) {
        Color c=pig?Color::FromArgb(237,153,161):Color::FromArgb(236,225,207);
        int k=adult?0:4;
        ellipse(g,c,x+7+k,y+9+k,28-2*k,16-2*k);
        ellipse(g,c,x+27,y+5+k,14-k,15-k);
        if (!pig) { ellipse(g,ink,x+13,y+12,8,7); ellipse(g,ink,x+29,y+7,5,6); }
        else ellipse(g,Color::FromArgb(215,112,128),x+36,y+11,7,6);
        line(g,ink,x+13,y+22-k,x+13,y+27-k,2);
        line(g,ink,x+26,y+22-k,x+26,y+27-k,2);
        ellipse(g,ink,x+34,y+9+k,2,2);
    }
    void drawPlant(Graphics^ g, bool melon,
        int x, int y, int daysRemaining)
    {
        Color leaf = Color::FromArgb(96, 155, 85);

        if (melon) {
            line(g, green,
                x + 5, y + 21,
                x + 31, y + 14, 3);

            ellipse(g, leaf,
                x + 8, y + 8, 12, 8);

            ellipse(g, leaf,
                x + 23, y + 19, 11, 8);

            if (daysRemaining == 1) {

                ellipse(g, Color::ForestGreen,
                    x + 17, y + 15, 11, 10);

                line(g, Color::YellowGreen,
                    x + 22, y + 15,
                    x + 21, y + 24, 1);
            }

            else if (daysRemaining == 0) {

                ellipse(g, Color::DarkGreen,
                    x + 12, y + 11, 21, 15);

                line(g, Color::YellowGreen,
                    x + 18, y + 12,
                    x + 17, y + 25, 2);

                line(g, Color::YellowGreen,
                    x + 26, y + 12,
                    x + 25, y + 25, 2);
            }
        }

        else {
            fill(g, Color::FromArgb(133, 93, 59),
                x + 19, y + 19, 5, 12);

            ellipse(g, leaf,
                x + 8, y + 3, 28, 23);

            if (daysRemaining == 0) {

                ellipse(g, red,
                    x + 13, y + 12, 7, 7);

                ellipse(g, red,
                    x + 26, y + 9, 7, 7);
            }
        }
    }
    void drawFarm(Graphics^ g) {
        panel(g,20,105,384,260,"01  FARMLAND","Click a ripe crop to harvest it.");
        label(g, L"西瓜 / 2 天", small, ink, 34, 159);
        label(g, L"蘋果 / 1 天",small,ink,34,258);
        for (int i=0;i<game->plants;++i) {
            for(int kind=0;kind<2;++kind) {
                bool melon=kind==0;
                int x=34+(i%6)*59, y=(melon?178:277)+(i/6)*40;
                bool ready=((melon?game->melons[i]:game->apples[i]).daysRemaining==0);
                fill(g,ready?pale:paper,x,y,54,36); border(g,Color::FromArgb(210,218,199),x,y,54,36);
                drawPlant(g, melon, x, y,
                    (melon ? game->melons[i] : game->apples[i]).daysRemaining);
                if(!ready) label(g,num((melon?game->melons[i]:game->apples[i]).daysRemaining)+"d",tiny,muted,x+39,y+20);
            }
        }
    }
    void drawRanch(Graphics^ g) {
        panel(g,20,377,384,320,"02  RANCH","Click an adult animal to use the knife (+2 meat).");
        label(g,"Pigs  "+num(game->pigCount)+"/"+num(game->ranchCapacity),small,ink,34,432);
        label(g,"Cows  "+num(game->cowCount)+"/"+num(game->ranchCapacity),small,ink,34,555);
        for(int kind=0;kind<2;++kind) {
            bool pig=kind==0;
            for(int i=0;i<(pig?game->pigCount:game->cowCount);++i) {
                int x=34+(i%8)*44, y=(pig?449:572)+(i/8)*36;
                bool adult=((pig?game->pigs[i]:game->cows[i]).daysRemaining==0);
                fill(g,adult?paper:pale,x,y,40,32);
                drawAnimal(g,pig,x-3,y-1,adult);
                if(!adult) label(g,"1d",tiny,muted,x+24,y+20);
            }
        }
    }
    void drawStation(Graphics^ g,bool pan,int x,int y) {
        const Station* sp = pan ? &game->pan[0] : &game->blender[0];
        const Station& s = *sp;
        fill(g,paper,x,y,290,138);
        label(g,pan?"FRYING PAN":"BLENDER",small,ink,x+12,y+10);
        if (pan) {
            ellipse(g,ink,x+15,y+37,47,34); ellipse(g,muted,x+20,y+41,37,25);
            line(g,ink,x+56,y+54,x+76,y+54,7);
        } else {
            fill(g,ink,x+25,y+65,34,7); fill(g,Color::FromArgb(160,201,193),x+30,y+32,24,32);
            fill(g,ink,x+28,y+28,28,5);
        }
        String^ status = "Idle";
        if(s.state!=Idle) {
            String^ prefix = s.state==Ready ? "READY  " : "Preparing  ";
            status = prefix + num(s.elapsed) + "s  " + name(s.ingredient);
        }
        label(g,status,body,s.state==Ready?darkGreen:ink,x+85,y+31);
        label(g,pan?"10s ready / >20s burns":"5s ready",tiny,muted,x+85,y+54);
        int limit=pan?20:5;
        fill(g,Color::FromArgb(214,211,198),x+85,y+73,192,6);
        if(s.state!=Idle) fill(g,s.state==Ready?green:gold,x+85,y+73,Math::Min(192,192*s.elapsed/limit),6);
        button(g,pan?"Pork":"Watermelon",x+9,y+98,86,28,s.state==Idle);
        button(g,pan?"Beef":"Apple",x+101,y+98,73,28,s.state==Idle);
        button(g,"Collect",x+180,y+98,101,28,s.state==Ready);
    }
    void drawKitchen(Graphics^ g) {
        panel(g,416,105,318,388,"03  KITCHEN","Cook and collect dishes before serving.");
        drawStation(g,true,430,161); drawStation(g,false,430,311);
        label(g,"Burnt meat must be discarded after 20 seconds.",tiny,muted,430,460);
    }
    void drawInventory(Graphics^ g) {
        panel(g,416,505,318,192,"INVENTORY","Raw ingredients and prepared orders");
        for(int i=0;i<ItemCount;++i) {
            int x=430+(i/4)*145,y=562+(i%4)*30;
            fill(g,i<4?paper:pale,x,y,140,25);
            label(g,name(i),tiny,ink,x+5,y+6);
            label(g,num(game->stock[i]),small,darkGreen,x+111,y+4);
        }
    }
    void drawRestaurant(Graphics^ g) {
        panel(g,746,105,514,592,"04  DINING ROOM","Click a table to serve its complete order or repair it.");
        for(int i=0;i<game->tables;++i) {
            int x=760+(i%3)*164,y=162+(i/3)*128;
            const Customer& c=game->customers[i];
            Color bg=c.broken?Color::FromArgb(249,226,220):!c.occupied?paper:c.waited>90?Color::FromArgb(253,217,213):c.waited>60?Color::FromArgb(255,242,204):pale;
            fill(g,bg,x,y,154,118); border(g,Color::FromArgb(215,214,199),x,y,154,118);
            label(g,"TABLE "+num(i+1),small,ink,x+8,y+6);
            if(c.broken) {
                label(g,"BROKEN",heading,red,x+8,y+33);
                label(g,"Repair $10",body,red,x+8,y+72);
                line(g,red,x+105,y+30,x+138,y+60,3); line(g,red,x+138,y+30,x+105,y+60,3);
                continue;
            }
            if(!c.occupied) { label(g,"Available",body,muted,x+8,y+45); continue; }
            Color person=c.waited>90?red:darkGreen;
            ellipse(g,person,x+123,y+9,17,17);
            fill(g,person,x+121,y+29,21,15);
            label(g,timeText(c.waited),small,c.waited>90?red:ink,x+8,y+26);
            if(c.mainDish>=0) label(g,name(c.mainDish),body,ink,x+8,y+46);
            if(c.drink>=0) label(g,name(c.drink),body,ink,x+8,y+62);
            bool ready=(c.mainDish<0||game->stock[c.mainDish]>0)&&(c.drink<0||game->stock[c.drink]>0);
            double price=(c.mainDish>=0&&c.drink>=0)?20:15; if(c.waited>90) price/=2;
            String^ orderLabel = ready ? "SERVE  " : "Order  ";
            label(g,orderLabel+money(price),small,ready?darkGreen:ink,x+8,y+85);
            fill(g,Color::White,x+8,y+106,138,5);
            fill(g,c.waited>90?red:c.waited>60?gold:green,x+8,y+106,Math::Min(138,c.waited*138/120),5);
        }
    }

    void drawProgressBar(Graphics^ g,
        int x, int y, int w, int h,
        float progress, Color color)
    {
        if (progress < 0)
            progress = 0;

        if (progress > 1)
            progress = 1;

        fill(g, Color::FromArgb(60, 60, 60),
            x, y, w, h);

        int progressWidth = (int)((w - 4) * progress);

        if (progressWidth > 0) {
            fill(g, color,
                x + 2, y + 2,
                progressWidth, h - 4);
        }

        border(g, Color::Black, x, y, w, h);
    }
    void drawFoodIcon(Graphics^ g, int item,
        int x, int y, int size)
    {
        switch (item) {

        case Pork:
            ellipse(g, Color::LightPink,
                x, y, size, size * 3 / 4);

            ellipse(g, Color::IndianRed,
                x + 3, y + 3,
                size - 6, size * 3 / 4 - 6);
            break;

        case Beef:
            ellipse(g, Color::DarkRed,
                x, y, size, size * 3 / 4);

            line(g, Color::LightPink,
                x + 5, y + 5,
                x + size - 5,
                y + size / 2, 2);
            break;

        case Watermelon:
            ellipse(g, Color::ForestGreen,
                x, y, size, size);

            ellipse(g, Color::YellowGreen,
                x + size / 3, y,
                size / 3, size);
            break;

        case Apple:
            ellipse(g, Color::Crimson,
                x, y + 3, size, size - 3);

            line(g, Color::SaddleBrown,
                x + size / 2, y + 5,
                x + size / 2, y - 3, 3);

            ellipse(g, Color::ForestGreen,
                x + size / 2, y - 3,
                size / 3, size / 4);
            break;

        case PorkChop:

            ellipse(g, Color::White,
                x, y, size, size);

            ellipse(g, Color::Peru,
                x + 4, y + 5,
                size - 8, size - 10);

            break;

        case Steak:

            ellipse(g, Color::White,
                x, y, size, size);

            ellipse(g, Color::SaddleBrown,
                x + 4, y + 5,
                size - 8, size - 10);

            line(g, Color::Maroon,
                x + 8, y + 8,
                x + size - 8,
                y + size - 8, 2);

            break;

        case MelonJuice:

            fill(g, Color::WhiteSmoke,
                x + 4, y,
                size - 8, size);

            fill(g, Color::Tomato,
                x + 7, y + 5,
                size - 14, size - 8);

            break;

        case BurntMeat:
        {
            int h = size * 3 / 4;
            ellipse(g, Color::DarkOrange, x, y, size, h);
            ellipse(g, Color::FromArgb(37, 29, 28),
                x + 1, y + 1, size - 2, h - 2);
            for (int j = 0; j < 3; ++j) {
                int u = x + size * (3 + j * 2) / 10;
                line(g, Color::DimGray, u, y + h / 4,
                    u - size / 8, y + h * 3 / 4, 2);
            }
            ellipse(g, Color::OrangeRed, x + size * 3 / 4, y + h / 2, 3, 3);
            break;
        }
        case AppleJuice:

            fill(g, Color::WhiteSmoke,
                x + 4, y,
                size - 8, size);

            fill(g, Color::Goldenrod,
                x + 7, y + 5,
                size - 14, size - 8);

            break;
        default:
            break;
        }
    }
    void drawWorld(Graphics^ g)
    {
        WorldObject objects[MAX_WORLD_OBJECTS];

        int n = game_world_objects(game, objects);
        int nearest = game_world_nearest(game, objects, n);

        fill(g, Color::FromArgb(145, 180, 120),
            25, 105, 1230, 593);

        fill(g, Color::FromArgb(170, 200, 130),
            25, 105, 385, 250);

        fill(g, Color::FromArgb(205, 179, 132),
            25, 365, 385, 333);

        fill(g, Color::FromArgb(228, 221, 205),
            420, 105, 320, 593);

        fill(g, Color::FromArgb(220, 192, 150),
            750, 105, 505, 593);

        label(g, L"農地", heading, ink, 35, 110);
        label(g, L"牧場", heading, ink, 35, 370);
        label(g, L"廚房", heading, ink, 430, 110);
        label(g, L"餐廳", heading, ink, 760, 110);

        for (int i = 0; i < n; i++) {

            WorldObject o = objects[i];
            int x = o.x;
            int y = o.y;

            switch (o.kind) {

            case WorldMelon:

                drawPlant(g, true, x - 7, y - 9,
                    game->melons[o.index].daysRemaining);

                break;

            case WorldApple:

                drawPlant(g, false, x - 7, y - 9,
                    game->apples[o.index].daysRemaining);

                break;

            case WorldPig:
                drawAnimal(g, true, x - 5, y - 5,
                    game->pigs[o.index].daysRemaining == 0);
                break;

            case WorldCow:
                drawAnimal(g, false, x - 5, y - 5,
                    game->cows[o.index].daysRemaining == 0);
                break;

            case WorldPan:
            {
                int t = game->pan[o.index].elapsed;

                fill(g, muted, x, y, o.w, o.h);


                ellipse(g, Color::Black,
                    x + 30, y + 10, 60, 45);


                ellipse(g, Color::DimGray,
                    x + 35, y + 15, 50, 35);


                line(g, Color::Black,
                    x + 85, y + 32,
                    x + 120, y + 32, 6);

                label(g, L"煎鍋", small,
                    Color::White, x + 8, y + 59);


                if (game->pan[o.index].state != Idle) {

                    if (game->pan[o.index].state == Working) {


                        drawFoodIcon(g, game->pan[o.index].ingredient,
                            x + 43, y + 20, 34);


                        for (int j = 0; j < 3; j++) {

                            double tSteam = animationTime * 1.2 + j * 0.33;
                            tSteam = tSteam - Math::Floor(tSteam);

                            float rise = (float)(tSteam * 24.0);

                            float drift = (float)(
                                Math::Sin(animationTime * 3.0 + j) * 4.0);

                            int alpha = (int)(
                                Math::Sin(tSteam * Math::PI) * 180);

                            float size = 5.0f + (float)tSteam * 7.0f;

                            SolidBrush^ steamBrush = gcnew SolidBrush(
                                Color::FromArgb(alpha, 255, 255, 255));

                            g->FillEllipse(steamBrush,
                                x + 43.0f + j * 12.0f + drift,
                                y + 15.0f - rise,
                                size, size * 1.4f);

                            delete steamBrush;
                        }


                        drawProgressBar(g,
                            x, y - 18, o.w, 12,
                            (t + accumulated / 1000.0f) / 10.0f,
                            Color::LimeGreen);

                        label(g, L"料理中 " + num(t) + L"/10秒",
                            small, ink, x, y - 35);
                    }

                    else if (game->pan[o.index].state == Ready) {


                        ellipse(g, Color::SaddleBrown,
                            x + 43, y + 20, 34, 25);

                        ellipse(g, Color::Peru,
                            x + 47, y + 23, 26, 19);


                        for (int j = 0; j < 3; j++) {

                            line(g, Color::Maroon,
                                x + 48 + j * 7, y + 25,
                                x + 48 + j * 7, y + 37, 2);
                        }


                        drawProgressBar(g,
                            x, y - 18, o.w, 12,
                            (20 - t) / 10.0f,
                            Color::Orange);

                        label(g, L"已熟！請按 E 取出",
                            small, Color::DarkGreen,
                            x, y - 35);
                    }

                    else {

                        drawFoodIcon(g, BurntMeat, x + 43, y + 20, 34);
                        for (int j = 0; j < 3; ++j) {
                            int rise = (int)((clock->ElapsedMilliseconds / 90 + j * 5) % 15);
                            ellipse(g, Color::FromArgb(175, 55, 50, 50),
                                x + 43 + 12 * j, y + 8 - rise, 9, 10);
                        }
                        label(g, L"已燒焦！按 E 取出丟棄", small, red, x, y - 35);
                    }
                }

                else {

                    label(g, L"等待食材",
                        small, Color::White,
                        x + 65, y + 59);
                }

                break;
            }
            case WorldBlender:
            {
                int t = game->blender[o.index].elapsed;


                fill(g, muted, x, y, o.w, o.h);


                fill(g, Color::DarkSlateGray,
                    x + 55, y + 42, 40, 12);


                fill(g, Color::LightBlue,
                    x + 60, y + 8, 30, 35);


                fill(g, Color::DimGray,
                    x + 57, y + 5, 36, 5);

                label(g, L"果汁機", small,
                    Color::White, x + 8, y + 59);

                if (game->blender[o.index].state != Idle) {


                    Color juiceColor =
                        game->blender[o.index].ingredient == Watermelon
                        ? Color::Tomato
                        : Color::Goldenrod;


                    fill(g, juiceColor,
                        x + 63, y + 18, 24, 23);

                    if (t < 5) {


                        for (int j = 0; j < 5; j++) {

                            double angle =
                                animationTime * 9.0 +
                                j * Math::PI * 2.0 / 5.0;

                            float bubbleX = (float)(
                                x + 72 + Math::Cos(angle) * 9);

                            float bubbleY = (float)(
                                y + 28 + Math::Sin(angle) * 7);

                            float size = (float)(
                                3.5 + Math::Sin(angle) * 1.2);

                            g->FillEllipse(Brushes::White,
                                bubbleX, bubbleY, size, size);
                        }


                        ellipse(g, Color::LimeGreen,
                            x + 72, y + 45, 6, 6);


                        drawProgressBar(g,
                            x, y - 18, o.w, 12,
                            (t + accumulated / 1000.0f) / 5.0f,
                            Color::LimeGreen);

                        label(g,
                            L"攪拌中 " + num(t) + L"/5秒",
                            small, ink, x, y - 35);
                    }

                    else {


                        drawProgressBar(g,
                            x, y - 18, o.w, 12,
                            1.0f, Color::LimeGreen);

                        label(g, L"完成！請按 E 取出",
                            small, Color::DarkGreen,
                            x, y - 35);
                    }
                }

                else {

                    label(g, L"等待水果",
                        small, Color::White,
                        x + 65, y + 59);
                }

                break;
            }
            case WorldStorage:
            {

                fill(g, Color::SaddleBrown,
                    x, y + 8, o.w, o.h);


                fill(g, Color::BurlyWood,
                    x, y, o.w, o.h - 5);

                border(g, Color::SaddleBrown,
                    x, y, o.w, o.h - 5);

                int item = game->storageItem[o.index];
                int count = game->storageCount[o.index];


                if (item >= 0 && count > 0) {

                    drawFoodIcon(g, item,
                        x + 20, y + 10, 30);

                    label(g, name(item),
                        tiny, ink, x + 5, y + 42);

                    label(g, num(count),
                        small, ink, x + 53, y + 5);
                }

                else {

                    label(g, L"空桌", small,
                        ink, x + 20, y + 20);
                }

                label(g, L"工作桌 " + num(o.index + 1),
                    tiny, ink, x, y + 65);

                break;
            }
            case WorldTrash:
            {

                fill(g, Color::DarkSlateGray,
                    x + 4, y + 10, o.w - 8, o.h - 10);


                border(g, Color::Black,
                    x + 4, y + 10, o.w - 8, o.h - 10);


                fill(g, Color::Gray,
                    x, y + 4, o.w, 9);


                fill(g, Color::DarkSlateGray,
                    x + 14, y, 12, 5);


                for (int j = 0; j < 3; j++) {

                    line(g, Color::Gray,
                        x + 10 + j * 10, y + 18,
                        x + 10 + j * 10, y + 43, 2);
                }

                if (game->selectedItem == BurntMeat) {
                    border(g, Color::Gold, x - 4, y - 4, o.w + 8, o.h + 8);
                }

                label(g, L"垃圾桶",
                    tiny, ink, x, y + 53);

                break;
            }
            case WorldTable:
            {
                const Customer* c = &game->customers[o.index];


                fill(g, Color::SaddleBrown,
                    x + 29, y - 10, 32, 20);

                fill(g, Color::SaddleBrown,
                    x + 29, y + 50, 32, 20);


                fill(g, c->broken ? red : Color::Peru,
                    x, y, o.w, o.h);

                border(g, Color::SaddleBrown,
                    x, y, o.w, o.h);

                if (c->occupied) {

                    int remaining = 120 - c->waited;

                    if (remaining < 0)
                        remaining = 0;


                    Color waitColor;

                    if (c->waited <= 60)
                        waitColor = Color::LimeGreen;

                    else if (c->waited <= 90)
                        waitColor = Color::Orange;

                    else
                        waitColor = Color::Red;


                    drawProgressBar(g,
                        x, y - 25,
                        o.w, 10,
                        remaining / 120.0f,
                        waitColor);


                    label(g,
                        L"剩餘 " + num(remaining) + L" 秒",
                        tiny, ink, x, y - 40);

                    ellipse(g, c->waited > 90 ? red : green,
                        x + 32, y + 42, 24, 24);

                    ellipse(g, Color::Bisque,
                        x + 37, y + 42, 14, 14);


                    if (c->mainDish >= 0) {

                        String^ text = name(c->mainDish);

                        if (c->mainDelivered)
                            text = L"主食已送達";

                        label(g, text, small,
                            c->mainDelivered ? Color::LightGreen : Color::White,
                            x + 5, y + 5);
                    }


                    if (c->drink >= 0) {

                        String^ text = name(c->drink);

                        if (c->drinkDelivered)
                            text = L"飲料已送達";

                        label(g, text, small,
                            c->drinkDelivered ? Color::LightGreen : Color::White,
                            x + 5, y + 20);
                    }

                    label(g, timeText(c->waited),
                        tiny, Color::White, x + 5, y + 35);
                }

                if (c->broken)
                    label(g, L"桌子損壞", small,
                        Color::White, x + 5, y + 20);

                break;
            }
            }


            if (i == nearest) {
                border(g, Color::Yellow,
                    x - 3, y - 3, o.w + 6, o.h + 6);

                label(g, "[E]", small,
                    Color::Black, x, y - 18);
            }
        }


        GraphicsState^ playerState = g->Save();


        g->TranslateTransform(game->playerX, game->playerY);


        float swing = (float)(
            Math::Sin(walkTime) * 4.0 * walkAmount);


        float bounce = (float)(
            Math::Abs(Math::Sin(walkTime))
            * 2.5 * walkAmount);


        float breathe = (float)(
            Math::Sin(animationTime * 3.0) * 1.0);


        ellipse(g, Color::FromArgb(45, 40, 45, 50),
            -15, 8, 30, 10);


        g->FillEllipse(Brushes::SaddleBrown,
            -10.0f, 7.0f + swing, 9.0f, 9.0f);


        g->FillEllipse(Brushes::SaddleBrown,
            1.0f, 7.0f - swing, 9.0f, 9.0f);


        g->TranslateTransform(0.0f, breathe - bounce);


        g->FillEllipse(Brushes::Bisque,
            -15.0f, -3.0f - swing, 8.0f, 10.0f);


        g->FillEllipse(Brushes::Bisque,
            7.0f, -3.0f + swing, 8.0f, 10.0f);


        ellipse(g, Color::FromArgb(70, 85, 95),
            -12, -9, 24, 24);


        ellipse(g, Color::WhiteSmoke,
            -11, -8, 22, 22);


        ellipse(g, Color::FromArgb(65, 145, 185),
            -8, -3, 16, 16);


        ellipse(g, Color::FromArgb(105, 185, 215),
            -5, 3, 10, 7);


        ellipse(g, Color::FromArgb(155, 105, 75),
            -13, -25, 26, 24);


        ellipse(g, Color::FromArgb(255, 218, 175),
            -12, -24, 24, 22);


        int eyeOffset = faceRight ? 2 : -2;


        double blinkTime = animationTime
            - Math::Floor(animationTime / 3.5) * 3.5;

        bool blink = blinkTime < 0.12;

        if (blink) {
            line(g, ink,
                -6 + eyeOffset, -13,
                -3 + eyeOffset, -13, 1);

            line(g, ink,
                3 + eyeOffset, -13,
                6 + eyeOffset, -13, 1);
        }
        else {
            ellipse(g, ink,
                -6 + eyeOffset, -16, 3, 5);

            ellipse(g, ink,
                3 + eyeOffset, -16, 3, 5);
        }


        ellipse(g, Color::FromArgb(255, 157, 145),
            -10, -10, 5, 3);

        ellipse(g, Color::FromArgb(255, 157, 145),
            5, -10, 5, 3);


        Pen^ smilePen = gcnew Pen(
            Color::FromArgb(145, 75, 65), 1.5f);

        g->DrawArc(smilePen,
            -4, -12, 8, 6, 15, 150);

        delete smilePen;


        ellipse(g, Color::FromArgb(200, 210, 220),
            -14, -32, 28, 14);


        ellipse(g, Color::White,
            -16, -36, 15, 14);

        ellipse(g, Color::White,
            -9, -41, 18, 18);

        ellipse(g, Color::White,
            1, -36, 15, 14);

        ellipse(g, Color::WhiteSmoke,
            -13, -29, 26, 10);


        int heldItem = game->selectedItem;

        if (heldItem >= 0 &&
            heldItem < ItemCount &&
            game->stock[heldItem] > 0) {

            int side = faceRight ? 1 : -1;


            line(g, Color::Bisque,
                8 * side, 0,
                18 * side, 3, 7);


            drawFoodIcon(g, heldItem,
                faceRight ? 12 : -36,
                -10, 24);


            label(g, num(game->stock[heldItem]),
                tiny, ink,
                faceRight ? 30 : -38, 13);
        }


        g->Restore(playerState);
    }
    void drawOverlay(Graphics^ g) {
        fill(g,Color::FromArgb(225,32,48,40),0,0,1280,800);
        fill(g,paper,330,185,620,430);
        if(game->phase==Won) {
            label(g,L"恭喜達成經營目標！",big,darkGreen,360,230);
            label(g,L"金錢："+money(game->money)+L"  /  目標："+money(game->goal),heading,ink,360,290);
            label(g,L"第 "+num(game->day)+L" 天  |  已服務 "+num(game->served)+L" 位客人",body,ink,360,330);
            button(g,	L"再玩一次",360,480,560,52,true); return;
        }
        if(paused && game->phase==Playing) {
            label(g,L"遊戲暫停",big,darkGreen,360,245);
            label(g,L"遊戲計時已暫停。",heading,ink,360,310);
            button(g, L"繼續遊戲",360,480,560,52,true); return;
        }
        label(g,L"第 "+num(game->day)+L" 天營業結束",big,darkGreen,360,205);
        label(g, L"目前金錢：" +money(game->money),heading,ink,360,253);
        label(g,L"選擇升級項目，或開始下一天。",body,ink,360,285);
        for (int i = 0; i < 4; i++) {

            Upgrade u = static_cast<Upgrade>(i);

            bool maxed =
                i == 0 ? game->plants >= MAX_PLANTS :
                i == 1 ? game->tables >= MAX_TABLES :
                i == 2 ? game->ranchCapacity >= MAX_ANIMALS :
                game->kitchenCount >= MAX_KITCHEN;

            String^ s =
                i == 0 ? L"擴大農地（增加植物）" :
                i == 1 ? L"擴大餐廳（增加餐桌）" :
                i == 2 ? L"擴大牧場（增加動物）" :
                L"擴大廚房（增加煎鍋及果汁機）";

            String^ priceLabel;

            if (maxed)
                priceLabel = L"已滿級";
            else
                priceLabel = money(game_cost(game, u));

            button(g, s + L"   " + priceLabel,
                360, 320 + i * 52, 560, 42,
                !maxed && game->money >= game_cost(game, u));
        }
        button(g,	L"開始下一天",360,530,560,52,true);
        label(g, utf8Text(game->message),
            tiny, muted, 360, 590);
    }
protected:
    virtual void OnPaint(PaintEventArgs^ e) override {
        Form::OnPaint(e);
        if(game==nullptr) return;
        calcScale();
        Graphics^ g=e->Graphics;

        g->SmoothingMode = SmoothingMode::AntiAlias;


        g->InterpolationMode =
            InterpolationMode::HighQualityBicubic;


        g->CompositingQuality =
            CompositingQuality::HighQuality;


        g->PixelOffsetMode =
            PixelOffsetMode::HighQuality;


        g->TextRenderingHint =
            System::Drawing::Text::TextRenderingHint::AntiAliasGridFit;
        g->TranslateTransform(offsetX,offsetY); g->ScaleTransform(scale,scale);
        fill(g,paper,0,0,1280,800);
        fill(g,darkGreen,0,0,1280,92);
        label(g, L"餐廳經營遊戲",body,Color::White,23,53);
        if (game->seconds < DAY_SECONDS) {

            label(g,
                L"第 " + num(game->day) + L" 天  " +
                timeText(DAY_SECONDS - game->seconds),
                heading, Color::White, 330, 18);
        }
        else {

            label(g,
                L"第 " + num(game->day) + L" 天  打烊服務中",
                heading, Color::Orange, 330, 18);
        }
        fill(g,Color::FromArgb(98,124,101),330,57,210,8);
        fill(g,gold,330,57,210*(DAY_SECONDS-game->seconds)/DAY_SECONDS,8);
        label(g,money(game->money),big,Color::White,590,12);
        label(g,L"目標：超過 "+money(game->goal),body,Color::White,592,52);
        label(g,L"已服務 "+num(game->served)+L"  |  流失 "+num(game->lost),body,Color::White,790,34);

        if (game->phase == Playing && !paused) {
            fill(g, gold, 206, 22, 108, 43);
            label(g, L"+1,000 元", body, ink, 232, 35);
        }
        button(g, L"暫停 [P]",1030,22,100,43,true);
        button(g, L"重來 [R]",1140,22,120,43,true);
        drawWorld(g);
        fill(g,darkGreen,20,722,1240,47);
        label(g, L"遊戲訊息",small,gold,34,726);
        label(g,utf8Text(game->message),body,Color::White,34,744);
        label(g,
            L"WASD：移動｜E：互動｜P：暫停｜R：重新開始",
            small, muted, 20, 774);
        if (game->phase!=Playing || paused) drawOverlay(g);
    }
private:
    bool hit(int px,int py,int x,int y,int w,int h) { return px>=x&&px<x+w&&py>=y&&py<y+h; }
    void restart() {
        bool wasPaused=paused; paused=true;
        if(MessageBox::Show(L"確定要從第一天重新開始嗎？",L"重新開始",MessageBoxButtons::YesNo,MessageBoxIcon::Question)==System::Windows::Forms::DialogResult::Yes) {
            game_reset(game, DEFAULT_GOAL); accumulated=0; paused=false;
        } else paused=wasPaused;
        lastMs=clock->ElapsedMilliseconds; Invalidate();
    }
    void timer1_Tick(Object^ sender, EventArgs^ e)
    {
        long long now = clock->ElapsedMilliseconds;
        long long delta = now - lastMs;

        lastMs = now;

        if (!paused && game->phase == Playing) {

            int dx = ((moveKeys & 8) != 0)
                - ((moveKeys & 2) != 0);

            int dy = ((moveKeys & 4) != 0)
                - ((moveKeys & 1) != 0);

            float dt = (float)delta / 1000.0f;


            float oldX = game->playerX;
            float oldY = game->playerY;


            game_world_move(game, dx, dy, dt);


            animationTime += dt;


            float mx = game->playerX - oldX;
            float my = game->playerY - oldY;

            double distance = Math::Sqrt(mx * mx + my * my);


            bool moving = distance > 0.001;


            walkTime += distance * 0.065;


            double target = moving ? 1.0 : 0.0;

            walkAmount += (target - walkAmount)
                * (1.0 - Math::Exp(-15.0 * dt));


            if (dx > 0)
                faceRight = true;
            else if (dx < 0)
                faceRight = false;

            accumulated += delta;

            while (accumulated >= 1000 &&
                game->phase == Playing) {

                game_tick(game);
                accumulated -= 1000;
            }

            if (game->phase != Playing)
                accumulated = 0;
        }

        Invalidate();
    }
    void keyDown(Object^ sender, KeyEventArgs^ e)
    {
        switch (e->KeyCode) {
        case Keys::W:
            moveKeys |= 1;
            break;
        case Keys::A:
            moveKeys |= 2;
            break;
        case Keys::S:
            moveKeys |= 4;
            break;
        case Keys::D:
            moveKeys |= 8;
            break;
        case Keys::E:

            if (!interactHeld && !paused) {

                game_world_interact(game);
            }

            interactHeld = true;

            break;
        case Keys::P:
            if (game->phase == Playing) {
                paused = !paused;
                lastMs = clock->ElapsedMilliseconds;
            }
            break;
        case Keys::R:
            restart();
            break;
        }

        Invalidate();
    }
    void keyUp(Object^ sender, KeyEventArgs^ e)
    {
        switch (e->KeyCode) {
        case Keys::W: moveKeys &= ~1; break;
        case Keys::A: moveKeys &= ~2; break;
        case Keys::S: moveKeys &= ~4; break;
        case Keys::D: moveKeys &= ~8; break;
        case Keys::E: interactHeld = false; break;
        }
    }

    void clearKeys(Object^ sender, EventArgs^ e)
    {
        moveKeys = 0;
        interactHeld = false;
    }
    void mouseDown(Object^ sender, MouseEventArgs^ e)
    {
        if (e->Button !=
            System::Windows::Forms::MouseButtons::Left)
            return;

        calcScale();

        int x = (int)((e->X - offsetX) / scale);
        int y = (int)((e->Y - offsetY) / scale);

        if (game->phase == Won) {

            if (hit(x, y, 360, 480, 560, 52)) {
                game_reset(game, DEFAULT_GOAL);
                paused = false;
                accumulated = 0;
                lastMs = clock->ElapsedMilliseconds;
            }
        }
        else if (game->phase == UpgradeMenu) {


            for (int i = 0; i < 4; i++) {

                if (hit(x, y, 360,
                    320 + i * 52, 560, 42)) {

                    game_upgrade(game, (Upgrade)i);
                }
            }


            if (hit(x, y, 360, 530, 560, 52)) {

                game_next_day(game);

                accumulated = 0;

                lastMs = clock->ElapsedMilliseconds;
            }
        }
        else if (paused) {

            if (hit(x, y, 360, 480, 560, 52)) {
                paused = false;
                lastMs = clock->ElapsedMilliseconds;
            }
        }
        else {

            if (hit(x, y, 206, 22, 108, 43))
                game_add_bonus(game);
            else if (hit(x, y, 1030, 22, 100, 43))
                paused = true;

            else if (hit(x, y, 1140, 22, 120, 43))
                restart();
        }

        Invalidate();
    }
};
}
