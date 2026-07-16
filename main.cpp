#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <time.h> 
#include <cmath>  
#include <cstdlib> 
#include <string> 
#include <iostream> 
#include <cstdio>   
using namespace sf;

//for circular movements
const double pi = 3.141592653589793238462643383279502884; // 40+ digits

//Functions for min and mx  
float custom_max_float(float a, float b)
 {
 return (a > b) ? a : b;
 }
float custom_min_float(float a, float b)
 {
 return (a < b) ? a : b;
 }
int custom_min_int(int a, int b)
 {
 return (a < b) ? a : b;
 }

//Namspace for text and colors
using namespace sf; 

//Global variables
const int M = 25;
const int N = 40; 
//Grid for tracking the movement
int grid[M][N] = {0};
//Player 1 movement =2
const int PLAYER1_TRAIL = 2;
//Player 2 movement =3
const int PLAYER2_TRAIL = 3;
//size of the siles in pixel
int ts = 18;
const int WINDOW_WIDTH = N * ts;
const int WINDOW_HEIGHT = M * ts;
//intial speed
float globalEnemySpeed = 1.0f;
//flag to switch the movement pattern from linear to circular or zigzag
bool switchPattern =false;
int speedIncreaseCounter =0;
const float SPEED_INCREMENT_PER_INTERVAL=0.2f;
//maximum possible enemies
const int MAX_ENEMIES = 20;
//Movement 0 linear 1 zigag and 2 circular
const int NUM_ENEMY_PATTERNS = 3;

//constants for score boards
const int MAX_SCORES_ON_BOARD = 5;
const char* SCOREBOARD_FILENAME = "scoreboard.txt";
//const for the menu
const int STATE_MainMenu = 0;
const int STATE_LevelSelect = 1;
const int STATE_Scoreboard = 2;
const int STATE_Playing = 3;
const int STATE_GameOver = 4;
int currentState = STATE_MainMenu;


//variables for storing the scores and the power ups 
int currentScoreP1 = 0;
int currentScoreP2 = 0;
int highScore = 0;
bool newHighScore = false;
//counter for the powerups
int bonusCounterP1 = 0;
int bonusCounterP2 = 0;
//counter for the freezes
int freezePowerUpsP1 = 0;
int freezePowerUpsP2 = 0;
//freeze time duration
float freezeTimer = 0.0f;
//check weather the game is frozen or not 
bool isFrozen =false;
int nextPowerUpScoreP1 = 50;
int nextPowerUpScoreP2 = 50;
int finalTime = 0;
//0 draw 1 player 1 wins 2 player 2 wins
int winner = 0;

//struct for the score board
struct ScoreEntry
{
    int score;
    int timeTaken;
};
ScoreEntry topScores[MAX_SCORES_ON_BOARD];

//Variable for selecting the level and the mode
int difficultyLevel = 1;
bool isContinuousMode = false;
int spawnIntervalCounter = 0;
//for checking the multiplayers or not 
bool isMultiplayer = false;
//function for converting the integer in to the string 
std::string intToString(int number)
{
    if(number==0)
    {
    return "0";
    }
    std::string str = " ";
    bool isNegative = false;

    // for handling the cases of the overflow in integer
    if (number==-2147483648)
    {
     return "-2147483648";
    }

    if(number<0)
    {
    isNegative = true;
    number=-number; 
    }
    while(number > 0)
    {
     int digit = number % 10;
     str = char('0'+digit)+str;
     number /= 10;
    }
    if (isNegative)
    {
    str = "-" + str;
    }
    return str;
}

//Base code
struct Enemy
{
    float x,y;
    float dx,dy;
    //varibales for checking the pattern 
    int patternType;
    float angle;
    float radius;
    float centerX,centerY;

    //Default constructor
    Enemy()
    {   
        x = 0.0f;
        y = 0.0f;
        dx = 0.0f;
        dy = 0.0f;
        //by default the pattern is linear 
        patternType = 0;
        angle = 0.0f;
        radius = 0.0f;
        centerX = 0.0f;
        centerY = 0.0f;

        // Keep the rest of the constructor logic
        int gridX, gridY;
        //safety to break infinite loop
        int maxAttempts = N*M;
        int attempts = 0;

        //Checking for the empty spot
            do {
                gridX =2+rand()%(N - 4);
                gridY =2+rand()%(M - 4);
                attempts++;
                if(attempts>maxAttempts)
                {
                //if we cant find any empty spot fall back
                gridX =N/2;
                gridY =M/2;
                std::cerr<< "Warning:Could not find empty spawn location for enemy after "<< maxAttempts <<"attempts.Defaulting to ("<<gridX<<"," << gridY<<")." <<std::endl;
                break;
                }
            } while (grid[gridY][gridX] != 0);

            //for checking the grid postion in the cells 
            x = static_cast<float>(gridX*ts)+ts/2.0f;
            y = static_cast<float>(gridY*ts)+ts/2.0f;


            //Intializing the direction for the linear and the zigzag
            do
            {
            dx=(1.5f+static_cast<float>(rand() % 20)/10.0f)*(rand() % 2 ? 1.0f : -1.0f);
            } while (std::abs(dx)<0.5f);
            //check that weather the speed is non zero 
            do
            {
            dy=(1.5f+static_cast<float>(rand() % 20) / 10.0f)*(rand()%2?1.0f:-1.0f);
            } while (std::abs(dy) < 0.5f); 
            //work for the circular pattern
            //angle 0 to 360 degree in radians
            angle=static_cast<float>(rand())/static_cast<float>(RAND_MAX)*2.0f*static_cast<float>(pi);
            radius=60.0f+static_cast<float>(rand() % 50);
            centerX=x+(rand()%(4*ts)-2*ts);
            centerY=y+(rand()%(4*ts)-2*ts);
            //To keep the center away from the edges
            centerX = custom_max_float(static_cast<float>(ts*2),custom_min_float(static_cast<float>(N - 2)*ts,centerX));
            centerY = custom_max_float(static_cast<float>(ts*2),custom_min_float(static_cast<float>(M - 2)*ts,centerY));
    } 


    //function for the  linear movement 
    void moveLinear()
    {
        if(isFrozen)
        {
         return;
        }
        float speedFactor =globalEnemySpeed;
        float currentDx =dx*speedFactor;
        float currentDy =dy*speedFactor;
        float nextX =x+currentDx;
        float nextY =y+currentDy;

        //collision check 
        bool bouncedX = false;
        bool bouncedY = false;
        //check for the collision 
        int checkGridX =(currentDx>0)?static_cast<int>((nextX+ts/2.0f-1.0f)/ts):static_cast<int>((nextX-ts/2.0f)/ts);
        int currentGridY =static_cast<int>(y/ts); 
        //check for the boundary
        if(nextX<ts/2.0f||nextX>=static_cast<float>(N * ts)-ts/2.0f)
        {
         //Logic for reversing and reseting the direction 
         dx = -dx; 
         nextX = x; 
         bouncedX = true;
        }
        //wall check
        else if(checkGridX>=0&&checkGridX<N&&currentGridY>=0&&currentGridY<M&&grid[currentGridY][checkGridX]==1)
        {
         //Logic for reversing and reseting the directionn
         dx = -dx; 
         nextX = x;
         bouncedX = true;
        }


         //collision in the y direction 
         int checkGridY =(currentDy>0)?static_cast<int>((nextY+ts/2.0f-1.0f)/ts):static_cast<int>((nextY-ts/2.0f)/ts);
         int currentGridX = static_cast<int>(x/ts); 
         // Boundary check
         if (nextY < ts/2.0f || nextY >= static_cast<float>(M * ts) - ts/2.0f)
        {
        dy = -dy; 
        nextY = y; 
        bouncedY = true;
        }
         // Wall check
         else if (checkGridY>=0&&checkGridY<M&&currentGridX>=0&&currentGridX<N&&grid[checkGridY][currentGridX]== 1)
         {
          dy=-dy; // Reverse direction
          nextY=y; // Reset position
          bouncedY=true;
         }


         //check each diagonal corner
         if (!bouncedX && !bouncedY)
         {
            int nextGridX_final = static_cast<int>(nextX/ts);
            int nextGridY_final = static_cast<int>(nextY/ts);
            // Check if the *exact next grid cell* the center moves into is a wall
            // Check weather it is in the bound or not
            if(nextGridX_final>=0&&nextGridX_final<N&&nextGridY_final>=0&&nextGridY_final<M&&grid[nextGridY_final][nextGridX_final]==1)
            {
            //Reverse the direction and reset the position
             dx = -dx;
             dy = -dy;
             nextX = x;
             nextY = y;
            }
         }

        //Update the next position
        x = nextX;
        y = nextY;

        //check that enemies always stay with the bound 
        x = custom_max_float(static_cast<float>(ts/2.0f),custom_min_float(static_cast<float>(N * ts)-ts/2.0f-1.0f,x));
        y = custom_max_float(static_cast<float>(ts/2.0f),custom_min_float(static_cast<float>(M * ts)-ts/2.0f-1.0f,y));
    }

    //zigzag function
    void moveZigZag()
     {
        if (isFrozen)
        {
         return;
        } 

        //reverse the direction to check the zigzag movemen
        //1 out of 80 chance perframe
        if(rand()%80==0)
        {
        dy=-dy;
        }
        //All the other movement is linear
        moveLinear();
    }

    //Function for the circular movement 
    void moveCircular()
    {
        if(isFrozen)
        {
        return; 
        }
        //rotation speed
        float angleIncrement =0.03f*globalEnemySpeed;
        //nextangle
        float nextAngle =angle+angleIncrement;
        float targetX =centerX+radius*std::cos(nextAngle);
        float targetY =centerY+radius*std::sin(nextAngle);

        //for checking the collision
        bool collided=false;
        float boundaryCheckRadius=ts/2.0f;

        // 1.Boundary collision checks
        if (targetX<boundaryCheckRadius||targetX>=static_cast<float>(N*ts)-boundaryCheckRadius||
            targetY<boundaryCheckRadius||targetY>=static_cast<float>(M*ts)-boundaryCheckRadius)
        {
         collided = true;
        }

        // 2.Wall collision
        if (!collided)
         {
            int targetGridX = static_cast<int>(targetX/ts);
            int targetGridY = static_cast<int>(targetY/ts);
            if (targetGridX>=0&&targetGridX<N&&targetGridY>=0&&targetGridY<M&&grid[targetGridY][targetGridX]==1)
            {
             collided = true;
            }
        }
        //collision responses
        if (collided)
         {
            //reset center radius and new postion
            centerX = x;
            centerY = y;
            //new random radius
            radius = 50.0f + static_cast<float>(rand() % 40);
            //new random angle
            angle = static_cast<float>(rand())/static_cast<float>(RAND_MAX)*2.0f*static_cast<float>(pi);

            //For checking the new center
            centerX = custom_max_float(static_cast<float>(ts*2),custom_min_float(static_cast<float>(N - 2)*ts,centerX));
            centerY = custom_max_float(static_cast<float>(ts*2),custom_min_float(static_cast<float>(M - 2)*ts,centerY));

        } else
        {
          //normal circular movement if no collison
          angle = nextAngle;
          //using fmod(0to360)
          angle=std::fmod(angle,2.0f*static_cast<float>(pi));
          if(angle<0.0f)
           {
            angle += 2.0f * static_cast<float>(pi);
           }
            //target changed
            x = targetX;
            y = targetY;
        }

        //check weather it is in the bound of the ground or not
        x = custom_max_float(static_cast<float>(ts/2.0f), custom_min_float(static_cast<float>(N * ts) - ts/2.0f - 1.0f, x));
        y = custom_max_float(static_cast<float>(ts/2.0f), custom_min_float(static_cast<float>(M * ts) - ts/2.0f - 1.0f, y));
    }


    //Move function calling the specific random function
    void move()
     {
        if(isFrozen)
        {
        return;
        } 

        switch (patternType)
         {
            case 0:
            {
            moveLinear();
            break;
            }
            case 1:
            {
            moveZigZag();
            break;
            } 
            case 2:
            {
             moveCircular();
             break;
            } 
            default:
            {
            moveLinear();
            break;
            }
        }
    }
}; 

//Flood fill assignement logic
void drop(int y, int x)
 {
    //stop blood flow to the boundries
    if (y < 0||y>=M||x<0||x>=N||grid[y][x]!=0)
    {
    return;
    }
    //-1 means that it is visited 
    grid[y][x] = -1;
    drop(y - 1, x); // Up
    drop(y + 1, x); // Down
    drop(y, x - 1); // Left
    drop(y, x + 1); // Right
}

//file handling fucntions 
void loadScoreboard()
 {
    //Intiallize the score to zero
    for (int i = 0;i<MAX_SCORES_ON_BOARD;++i)
     {
     topScores[i].score = 0;
     topScores[i].timeTaken = 0;
    }
    //open for reading 
    FILE* file =fopen(SCOREBOARD_FILENAME,"r");
    if (file == NULL)
    {
     return;
    }

    //Read maximum score on the board
    for(int i=0;i<MAX_SCORES_ON_BOARD;++i)
     {
      //secessfully read the two integers
      if(fscanf(file,"%d %d",&topScores[i].score,&topScores[i].timeTaken)!= 2)
        {
          break;
        }
    }
    fclose(file); 

    //Update high score from the loaded file 
    highScore=(MAX_SCORES_ON_BOARD>0&&topScores[0].score>0)?topScores[0].score:0;
}

void saveScoreboard()
 {  
    //open for writting the score 
    FILE* file=fopen(SCOREBOARD_FILENAME,"w");
    if(file == NULL) 
    {
      std::cerr << "Error: Could not open " << SCOREBOARD_FILENAME << " for writing." << std::endl;
      return;
    }
    //Writting top score in the file 
    for(int i = 0; i < MAX_SCORES_ON_BOARD; ++i)
    {
        fprintf(file,"%d %d\n",topScores[i].score,topScores[i].timeTaken);
    }
    fclose(file);
}

//update the scoreboard if new score qualifies for the board
bool updateScoreboard(int newScore,int time)
 {  
    //Where new score would be inserted at this postion
    int insertPos = -1;
    //check for the position where new score would be inserted 
    for (int i = 0;i<MAX_SCORES_ON_BOARD;++i)
     {
        if(newScore>topScores[i].score)
         {
          //position find here
          insertPos = i;
          break; 
        }
    }
    //No high score
    if(insertPos==-1)
    { 
    return false;
    } 

    //making space for the new entry
    for(int i=MAX_SCORES_ON_BOARD-2;i>=insertPos;--i)
    {
      if(i + 1<MAX_SCORES_ON_BOARD)
        {
         topScores[i + 1]=topScores[i];
        }
    }

    // Insert new score and time 
    topScores[insertPos].score = newScore;
    topScores[insertPos].timeTaken = time;
    //flag for the topscore
    bool firstPlaceChanged =(insertPos == 0);
    highScore=topScores[0].score; // Update global high score variable

    return firstPlaceChanged; // Return true only if #1 score is new (for highlighting)
}

//Helper functin for creating the text center at orgin 
void setupText(Text& text,Font& font,const std::string& content,int charSize,float posY,Color color = Color::White)
{
    text.setFont(font);
    text.setString(content);
    text.setCharacterSize(charSize);
    text.setFillColor(color);
    FloatRect textRect = text.getLocalBounds();
    text.setOrigin(textRect.left + textRect.width/ 2.0f,textRect.top+textRect.height/2.0f);
    text.setPosition(static_cast<float>(WINDOW_WIDTH) / 2.0f, posY);
}

int main()
{   
    //random number generator
    srand(static_cast<unsigned int>(time(0)));
    //for loading the scoreboard
    loadScoreboard();

    //sfml function for managing the window size 
    RenderWindow window(VideoMode(WINDOW_WIDTH, WINDOW_HEIGHT), "Xonix Game!");
    window.setFramerateLimit(60);

    Music Theme_sound;
    if (!Theme_sound.openFromFile("sounds/MEGALOVANIA.ogg")){
        std::cerr << "ERROR: Missing sounds/Asgores.ogg!" << std::endl;
        return -1; // Exit if music is critical
    }
    Theme_sound.setLoop(true);
    Theme_sound.play();
    Theme_sound.setVolume(60.f);






    Music backgroundMusic;
    if (!backgroundMusic.openFromFile("sounds/Asgores.ogg")){
        std::cerr << "ERROR: Missing sounds/backtheme.ogg!" << std::endl;
        return -1; // Exit if music is critical
    }
    backgroundMusic.setLoop(true);
    backgroundMusic.stop();


    Music Killed;
    if (!Killed.openFromFile("sounds/KILLED.ogg")){
        std::cerr << "ERROR: Missing sounds/killed.mp3!" << std::endl;
        return -1; // Exit if music is critical
    }
    Killed.stop();
    // Texture and sprite from sfml 
    //load images in to the texture and assign these texture to the sprite 
    Texture t1, t2, t3, tBackground;
    // Add error checking for texture loading
    if (!t1.loadFromFile("images/tiles.png"))
    {
    std::cerr<<"Error loading images/tiles.png"<<std::endl;
    return -1;
    }
    if(!t2.loadFromFile("images/gameover.png"))
    {
    std::cerr<<"Error loading images/gameover.png"<<std::endl;
    return -1;
    }
    if(!t3.loadFromFile("images/enemy.png"))
    { 
    std::cerr<<"Error loading images/enemy.png"<<std::endl;
    return -1;
    }
    if(!tBackground.loadFromFile("images/backg.jpg"))
    {
    std::cerr<<"Error loading images/backg.jpg"<<std::endl;
    return -1;
    }
    Sprite sTile(t1),sGameover(t2),sEnemy(t3),sBackground(tBackground);
    //sprite for the player2
    Sprite sPlayer2(t1); 

    // Set origins for centering or positioning
    sGameover.setOrigin(sGameover.getLocalBounds().width/2.0f,sGameover.getLocalBounds().height/2.0f);
    sGameover.setPosition(static_cast<float>(WINDOW_WIDTH)/2.0f,static_cast<float>(WINDOW_HEIGHT)/2.0f-100.0f);
    sEnemy.setOrigin(static_cast<float>(t3.getSize().x) / 2.0f, static_cast<float>(t3.getSize().y)/2.0f);
    sBackground.setPosition(0.0f, 0.0f);

    //Font and text used
    Font font;
    //Multiple font paths
    if (!font.loadFromFile("arial.ttf"))
     {   //ubnto path
        if(!font.loadFromFile("/usr/share/fonts/truetype/msttcorefonts/arial.ttf"))
        {   //linux font
            if (!font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"))
             {   //window path
                 if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf"))
                 { 
                  std::cerr << "Error loading font (arial.ttf or fallback). Please ensure a font file is available." << std::endl;
                  return -1;
                 }
            }
        }
    }

    //Text for the single player and multiplayer score time etc
    Text scoreText("Score: 0", font, 20); scoreText.setFillColor(Color::White); scoreText.setPosition(5.0f, 5.0f);
    Text timeText("Time: 0s", font, 20); timeText.setFillColor(Color::White); timeText.setPosition(5.0f, 30.0f);
    Text moveText("Moves: 0", font, 20); moveText.setFillColor(Color::White); moveText.setPosition(5.0f, 55.0f);
    Text powerUpText("Freeze: 0", font, 20); powerUpText.setFillColor(Color::Cyan); powerUpText.setPosition(5.0f, 80.0f);

    //P1 and P2 left text score board etc
    //colour blueish color P1
    Text scoreTextP1("P1 Score: 0", font, 20); scoreTextP1.setFillColor(Color(0, 150, 255)); scoreTextP1.setPosition(5.0f, 5.0f); 
    Text powerUpTextP1("P1 Freeze: 0", font, 20); powerUpTextP1.setFillColor(Color::Cyan); powerUpTextP1.setPosition(5.0f, 80.0f);
    //organish text P2
    Text scoreTextP2("P2 Score: 0", font, 20); scoreTextP2.setFillColor(Color(255, 150, 0));
    //Right align the text getbound to make it fixed
    FloatRect p2ScoreBounds = scoreTextP2.getLocalBounds();
    scoreTextP2.setOrigin(p2ScoreBounds.left + p2ScoreBounds.width, p2ScoreBounds.top);
    scoreTextP2.setPosition(WINDOW_WIDTH - 5.0f, 5.0f);
    Text powerUpTextP2("P2 Freeze: 0", font, 20);
    powerUpTextP2.setFillColor(Color::Cyan);
    // Right-align P2 text (set origin to top-right)
    FloatRect p2PowerBounds = powerUpTextP2.getLocalBounds();
    powerUpTextP2.setOrigin(p2PowerBounds.left + p2PowerBounds.width, p2PowerBounds.top);
    powerUpTextP2.setPosition(WINDOW_WIDTH - 5.0f, 80.0f);


    //Menu Text
    Text titleText,startSinglePlayerText,startMultiplayerText,scoreboardText,exitText;
    setupText(titleText, font, "X O N I X",40,WINDOW_HEIGHT * 0.2f,Color::Cyan);
    setupText(startSinglePlayerText,font,"Start Single Player",24,WINDOW_HEIGHT * 0.4f);
    setupText(startMultiplayerText,font,"Start Multiplayer",24,WINDOW_HEIGHT * 0.5f);
    setupText(scoreboardText, font,"Scoreboard",24,WINDOW_HEIGHT * 0.6f);
    setupText(exitText,font,"Exit Game",24,WINDOW_HEIGHT * 0.7f);

    //Level text in the menu
    Text levelTitleText,easyText,mediumText,hardText,continuousText,levelBackText;
    setupText(levelTitleText,font,"Select Difficulty",30,WINDOW_HEIGHT*0.2f,Color::Yellow);
    setupText(easyText,font,"Easy (2 Enemies)",24,WINDOW_HEIGHT * 0.35f);
    setupText(mediumText,font,"Medium (4 Enemies)",24,WINDOW_HEIGHT * 0.45f);
    setupText(hardText,font,"Hard (6 Enemies)",24,WINDOW_HEIGHT * 0.55f);
    setupText(continuousText,font,"Continuous Mode",24,WINDOW_HEIGHT * 0.65f);
    setupText(levelBackText,font,"Back",24,WINDOW_HEIGHT * 0.8f);

    // Scoreboard Text
    Text scoreboardTitleText,scoreboardBackText;
    //Array to hold the text in lines on score board
    Text scoreLines[MAX_SCORES_ON_BOARD];
    setupText(scoreboardTitleText,font,"High Scores",30,WINDOW_HEIGHT*0.15f,Color::Magenta);
    for(int i=0; i<MAX_SCORES_ON_BOARD; ++i)
    {
        scoreLines[i].setFont(font);
        scoreLines[i].setCharacterSize(20);
        scoreLines[i].setFillColor(Color::White);
        //postioned line one and other its above
        scoreLines[i].setPosition(WINDOW_WIDTH * 0.3f, WINDOW_HEIGHT * (0.3f + i * 0.1f));
    }
    setupText(scoreboardBackText,font,"Back",24,WINDOW_HEIGHT * 0.85f);

    //Gameover text at the center 
    Text finalScoreText,restartText,mainMenuText,gameOverExitText,winnerText;
    setupText(finalScoreText,font,"Final Score: 0",24,WINDOW_HEIGHT * 0.5f);
    //Text for the display of the  winner 
    setupText(winnerText,font, "",26,WINDOW_HEIGHT * 0.58f,Color::Green);
    //adjusting the vertical the postion
    setupText(restartText,font,"Restart",24,WINDOW_HEIGHT * 0.68f);
    //adjusting the vertical postion 
    setupText(mainMenuText,font,"Main Menu",24,WINDOW_HEIGHT * 0.78f);
    //vertical postion 
    setupText(gameOverExitText,font,"Exit Game",24,WINDOW_HEIGHT * 0.88f);

    //Variable used in the games
    //counter for checking the number of the enemies 
    int enemyCount = 0;
    //array to hold the enemies
    Enemy enemies[MAX_ENEMIES];
    // Player 1 State
    //Grid cordinates
    int playerX=0,playerY=0;
    //Direction(-1,0,1)
    int playerDX=0,playerDY=0;
    //check player on the trial or not
    bool playerIsDrawing=false;
    //Timer to control the  player 1 speed
    float playerMoveTimer = 0.0f;
    // Player 2 State
    //same things for the player 2
    int player2X=0,player2Y=0;
    int player2DX=0,player2DY=0;
    bool player2IsDrawing=false;
    float player2MoveTimer=0.0f;
    //counting the number of tials
    int moveCount = 0;
    //flag for checing game is running or not 
    bool gameActive = true;
    // delay the movement of the player by o.05 milli seconds
    float playerMoveDelay = 0.05f;
    //to check the framedrop
    Clock frameClock;
    //To measure the time condition 
    Clock gameClock;
    //Postion of the enemy  in the X direction
    int enemyGridXPositions[MAX_ENEMIES];
    //Postion of the enemy  in the Y direction 
    int enemyGridYPositions[MAX_ENEMIES]; 
    //TO mark the enemy  in the floodfill algorithm
    int numEnemyPositionsToTrack = 0; 

    //Lamda function for resetting
    auto resetGrid = [&]()
     {
        for (int i = 0; i < M; i++)
            for (int j = 0; j < N; j++)
                //if it is on the border set1 other wise keep it empty
                grid[i][j]=(i==0||j==0||i==M-1||j==N-1)?1:0;
    };

    //score revised system
    auto performFill =[&](int playerID)
    {
    int currentThreshold=0;

        //To stop the movement of the player after intializing the stateframe
        if (playerID==1)
        {
        playerIsDrawing=false;
        playerDX=0;
        playerDY=0;
        } else if (playerID==2)
        {
        player2IsDrawing=false;
        player2DX=0;
        player2DY=0;
        }

        //Marking the enemy postion
        //Reset
        numEnemyPositionsToTrack = 0;
        for(int i=0; i<enemyCount; ++i)
        {
        //Enemy grid X and Y
        int ex=static_cast<int>(enemies[i].x/ts);
        int ey=static_cast<int>(enemies[i].y/ts);
            //Check the  bound the enemy 
        if(ex>0&&ex<N-1&&ey>0&&ey<M-1&&grid[ey][ex]==0)
            {
             if(numEnemyPositionsToTrack<MAX_ENEMIES)
                {
                //Store X 
                enemyGridXPositions[numEnemyPositionsToTrack] = ex;
                //Store Y
                enemyGridYPositions[numEnemyPositionsToTrack] = ey;
                //Completly mark the grid
                grid[ey][ex] = -2; 
                numEnemyPositionsToTrack++;
                }
            }
        }

        // 2.Flood fill mark the enemy postion
        for (int i=0;i<numEnemyPositionsToTrack;++i)
        {
        //Acessing the Y from the array
        int startY = enemyGridYPositions[i];
        //Accessing the X from the array 
        int startX = enemyGridXPositions[i];
            //If previously marked it havebeen filled by another enemey
            if(grid[startY][startX]==-2)
            {
            grid[startY][startX] = 0; 
            drop(startY, startX);  
            }
        }

        //Logic for the score calculation 
        int filledCount=0;
        for(int i=1;i<M-1;i++)
         { //Ignore border 
            for(int j=1;j<N-1;j++)
            {
            int currentCell=grid[i][j];
            if(currentCell==-1)
            {//Enemy side reset it to 0
            grid[i][j]=0;
            }
            //counter the player trial 
            else if(currentCell==0||currentCell==PLAYER1_TRAIL||currentCell==PLAYER2_TRAIL)
            {
            grid[i][j] = 1;
            filledCount++;
            }
            else if(currentCell==-2)
            {
            grid[i][j]=0;
            }
            }
        }
         // Clean trails that might touch the border and not get reset otherwise by the inner loop fill logic
         for (int i = 0; i < M; i++)
         {
         if(grid[i][0]!=1)
         {
         grid[i][0] = 1;
         }
         if(grid[i][N-1]!=1)
         {
         grid[i][N-1] = 1;
         }
         }
         //Prevent unnecessary write 
        for (int j=0;j<N;j++)
        { 
        if(grid[0][j]!=1)
        {
        grid[0][j] = 1;
        }
        if(grid[M-1][j]!=1)
        {
        grid[M-1][j] = 1;
        }
        }


        //score reward system based upon the fill count 
        if (filledCount>0)
        {
            //pointer to the specific variable 
        int* scorePtr=nullptr;
        int* bonusCounterPtr=nullptr;
        int* freezePtr=nullptr;
        int* nextPowerUpPtr=nullptr;
        //Check the player ID 
        if(playerID==1)
        {
        scorePtr=&currentScoreP1;
        bonusCounterPtr=&bonusCounterP1;
        freezePtr=&freezePowerUpsP1;
        nextPowerUpPtr=&nextPowerUpScoreP1;
        if(bonusCounterP1>=3)
        {
        currentThreshold=5;
        }
        }else
        {//score for the player 2
        scorePtr=&currentScoreP2;
        bonusCounterPtr=&bonusCounterP2;
        freezePtr=&freezePowerUpsP2;
        nextPowerUpPtr=&nextPowerUpScoreP2;
       if(bonusCounterP2>=3)
       {
       currentThreshold = 5;
       }
}      
       //Default one point per tile 
       int currentMultiplier=1;
       //Threshold for the bonous
       int currentThreshold=10;
       bool bonusAchieved=false;
       //Check weather the bonus threshold is lower or not
        if(*bonusCounterPtr>=3)
        {
        currentThreshold=5;
        }
        // Check for the fill ground 
        if(filledCount>currentThreshold)
        { // USE currentThreshold after declaration/modification
        bonusAchieved = true;
        if(*bonusCounterPtr>=5)
        {
        currentMultiplier = 4;
        }
        else
        {
        currentMultiplier = 2;
        }
        }
        int pointsToAdd=filledCount*currentMultiplier;
        *scorePtr += pointsToAdd;
        if(bonusAchieved)
        {
        (*bonusCounterPtr)++;
        }
         //Sum all the powerups
         //freeze up
        while(*scorePtr>=*nextPowerUpPtr)
        {
        (*freezePtr)++;
        int currentThresholdPassed=*nextPowerUpPtr;
        if(currentThresholdPassed==50)
        {
        *nextPowerUpPtr = 70;
        } 
        else if(currentThresholdPassed==70)
        {
        *nextPowerUpPtr=100;
        }
        else if(currentThresholdPassed==100)
        {
        *nextPowerUpPtr=130;
        }
        else
        {
        //For every 30 increase
        *nextPowerUpPtr += 30;
        }
        }
        } 
    };
    auto resetGame=[&]()
    {
    resetGrid();
    //Reset the player states
    playerX=1;
    //stop at the left corner
    playerY=1;
    playerDX=0;
    playerDY=0;
    playerIsDrawing =false;
    playerMoveTimer = 0.0f;
    currentScoreP1 = 0;
    bonusCounterP1 = 0;
    freezePowerUpsP1 = 0;
    nextPowerUpScoreP1 = 50;
    //IF it is the multiplayer
    if(isMultiplayer)
    {
    //Player intially started from the down right
    player2X = N - 2;
    player2Y = M - 2;
    player2DX = 0;
    player2DY = 0;
    player2IsDrawing = false;
    player2MoveTimer = 0.0f;
    currentScoreP2 = 0;
    bonusCounterP2 = 0;
    freezePowerUpsP2 = 0;
    nextPowerUpScoreP2 = 50;
    }
    else
    {
    //To ensure if the mode is not the multiplayer player 2 disables
    player2X = -1;
    player2Y = -1;
    player2DX = 0;
    player2DY = 0;
    player2IsDrawing = false;
    currentScoreP2 = 0;
    bonusCounterP2 = 0;
    freezePowerUpsP2 = 0;
    nextPowerUpScoreP2 = 50;
    }
    //Reset the gamesharing variable 
    moveCount=0;
    newHighScore=false;
    winner=0;
    freezeTimer=0.0f;
    isFrozen=false;
    finalTime=0;
    speedIncreaseCounter = 0;
    switchPattern=false;
    spawnIntervalCounter=0;
    //Determine the intial enemy count 
    if(isContinuousMode)
    {
    //At the begining the enemy is 2
    enemyCount=2; 
    globalEnemySpeed=0.9f;
    }
    else
    {
    switch(difficultyLevel)
    {
    case 1://Easy
    {
    enemyCount = 2;
    globalEnemySpeed=0.8f;
    break;
    }
    case 2://medium
    {
    enemyCount = 4;
    globalEnemySpeed = 1.0f;
    break;
    }
    case 3:
    {
    enemyCount = 6;
    globalEnemySpeed = 1.2f;
    break;
    }
    default:
    {
    enemyCount = 4;
    globalEnemySpeed = 1.0f;
    break;
    }
    }
    }
    //Ensuring that the enemy not greater then the max
    enemyCount=custom_min_int(enemyCount,MAX_ENEMIES);

        //Creating the enemies using the constructor
        for(int i=0;i<enemyCount;++i)
        {
        enemies[i]=Enemy();
        }

    gameClock.restart();
    gameActive = true; 
    };
    //Main  game loopp 
    while (window.isOpen())
    {
    //Calculate the time  frame 
    float dt=frameClock.restart().asSeconds();
    if(dt>0.1f)
    {
    dt = 0.1f;
    }
    //Getting  the mouse postion releative to the pixels
    Vector2i mousePixelPos = Mouse::getPosition(window);
    //Converting it in the real world coordinates 
    Vector2f mouseWorldPos = window.mapPixelToCoords(mousePixelPos);
        Event e;
        while(window.pollEvent(e))
        {
        if(e.type==Event::Closed)
        {
        window.close();
        }
        //Handle events based upon the gamestate
            switch(currentState)
            {
                
                case STATE_MainMenu:
                backgroundMusic.stop();
                   if (e.type == Event::MouseButtonPressed && e.mouseButton.button == Mouse::Left)
                    {
                        if(startSinglePlayerText.getGlobalBounds().contains(mouseWorldPos))
                        { 
                        isMultiplayer=false;
                        currentState = STATE_LevelSelect;
                        }
                        else if(startMultiplayerText.getGlobalBounds().contains(mouseWorldPos))
                        {
                        isMultiplayer=true;
                        currentState = STATE_LevelSelect;
                        }
                        else if(scoreboardText.getGlobalBounds().contains(mouseWorldPos))
                        {
                        loadScoreboard();
                        currentState = STATE_Scoreboard;
                        } 
                        //Load fresh score
                        else if(exitText.getGlobalBounds().contains(mouseWorldPos))
                        {
                        window.close();
                        }
                    }
                    //Escape key form the main menu 
                    if(e.type==Event::KeyPressed&&e.key.code==Keyboard::Escape)
                    {
                    window.close();
                    }
                    break;

                case STATE_LevelSelect: 
                backgroundMusic.stop();
                        if(e.type==Event::MouseButtonPressed&&e.mouseButton.button==Mouse::Left)
                        {
                         bool levelChosen=false;
                         if(easyText.getGlobalBounds().contains(mouseWorldPos))
                         {
                         difficultyLevel=1;
                         isContinuousMode=false;
                         levelChosen=true;
                         Theme_sound.stop();
                         backgroundMusic.play();
                        }
                        else if(mediumText.getGlobalBounds().contains(mouseWorldPos))
                        {
                        difficultyLevel = 2;
                        isContinuousMode = false;
                        levelChosen = true;
                        Theme_sound.stop();
                        backgroundMusic.play();
                        
                        }
                        else if(hardText.getGlobalBounds().contains(mouseWorldPos))
                        {
                        difficultyLevel = 3;
                        isContinuousMode = false;
                        levelChosen = true;
                        Theme_sound.stop();
                        backgroundMusic.play();
                        }
                        //continious mode text
                        else if(continuousText.getGlobalBounds().contains(mouseWorldPos))
                        {
                        difficultyLevel = 1;
                        isContinuousMode = true;
                        levelChosen = true;
                        Theme_sound.stop();
                        backgroundMusic.play();
                        } 
                        else if(levelBackText.getGlobalBounds().contains(mouseWorldPos))
                        {
                        currentState = STATE_MainMenu;
                        }

                        if(levelChosen)
                        {
                        //reset the game 
                        resetGame();
                        currentState=STATE_Playing;
                        }
                     }
                     //Escape key back option
                     if(e.type==Event::KeyPressed&&e.key.code==Keyboard::Escape)
                     {
                      currentState=STATE_MainMenu;
                     }
                     break; 
                    case STATE_Scoreboard:
                    if(e.type==Event::MouseButtonPressed&&e.mouseButton.button==Mouse::Left)
                    {
                    if(scoreboardBackText.getGlobalBounds().contains(mouseWorldPos))
                    {
                    currentState=STATE_MainMenu;
                    }
                    }
                    //option to go to the back when pressing the escape  button 
                     if(e.type==Event::KeyPressed&&e.key.code==Keyboard::Escape)
                    {
                    currentState=STATE_MainMenu;
                    }
                    break; 

                case STATE_Playing:
                
                    if (e.type == Event::KeyPressed)
                    {
                        
                        if(e.key.code==Keyboard::Escape)
                        {
                        gameActive=false;
                        } 
                        else if(e.key.code==Keyboard::Space)
                        { 
                        if(freezePowerUpsP1>0&&!isFrozen)
                        { 
                        freezePowerUpsP1--;
                        isFrozen = true;
                        freezeTimer = 3.0f;
                        }
                        }
                        else if(isMultiplayer&&e.key.code==Keyboard::LShift)
                        { 
                        //Left Shift
                        if(freezePowerUpsP2>0&&!isFrozen)
                        {
                        
                        freezePowerUpsP2--;
                        isFrozen= true;
                        freezeTimer = 3.0f;
                        }
                        }

                        //Player movement logic 
                        else if(gameActive)
                        {
                        //Player 1 is with the arrow key movement 
                            if(e.key.code==Keyboard::Left)
                            {
                               if(playerDX != 1)
                               {
                                playerDX = -1;
                                playerDY = 0;
                               }
                            } //Prevent instead 180
                            else if(e.key.code==Keyboard::Right)
                            {
                            if(playerDX != -1)
                            {
                            playerDX = 1;
                            playerDY = 0;
                            }
                            } // playerDX = 1; playerDY = 0;
                            else if(e.key.code==Keyboard::Up)
                            {
                            if(playerDY != 1)
                            {
                            playerDX =0;
                            playerDY =-1;
                            }
                            } // playerDX = 0; playerDY = -1;
                            else if(e.key.code==Keyboard::Down)
                            {
                            if(playerDY!=-1)
                            {
                            playerDX = 0;
                            playerDY = 1;
                            }
                            } // playerDX = 0; playerDY = 1;

                            //control changes for the multiplayer
                            if (isMultiplayer)
                            {
                            if(e.key.code == Keyboard::A)
                            {
                            if(player2DX != 1)
                            {
                            player2DX = -1;
                            player2DY = 0;
                            }
                            } // player2DX = -1; player2DY = 0;
                            else if(e.key.code==Keyboard::D)
                            {
                            if(player2DX!=-1)
                            {
                            player2DX = 1;
                            player2DY = 0;
                            }
                            } // player2DX = 1; player2DY = 0;
                            else if(e.key.code==Keyboard::W)
                            {
                            if(player2DY!=1)
                            {
                            player2DX = 0;
                            player2DY = -1;
                            }
                            } // player2DX = 0; player2DY = -1;
                            else if(e.key.code==Keyboard::S)
                            {
                            if(player2DY!=-1)
                            {
                            player2DX = 0;
                            player2DY = 1;
                            }
                            } // player2DX = 0; player2DY = 1;
                            }
                        } 
                        // end player movement input check
                    }
                
                    break; // Playing

                case STATE_GameOver: 
                
                backgroundMusic.stop();
                
                
                // Mouse Controls for Game Over Screen
                if(e.type==Event::MouseButtonPressed&&e.mouseButton.button==Mouse::Left)
                {
                if(restartText.getGlobalBounds().contains(mouseWorldPos))
                {
                resetGame();
                currentState = STATE_Playing;
                backgroundMusic.play();
                }
                else if(mainMenuText.getGlobalBounds().contains(mouseWorldPos))
                {
                currentState = STATE_MainMenu;
                Theme_sound.play();
                }
                else if(gameOverExitText.getGlobalBounds().contains(mouseWorldPos))
                {
                window.close();
                }
                }
                    //Keyboard working for the gameover menu
                    if(e.type==Event::KeyPressed)
                    {
                    if(e.key.code==Keyboard::Enter||e.key.code==Keyboard::Space)
                    {
                    resetGame();
                    currentState=STATE_Playing;
                    }
                    else if(e.key.code == Keyboard::Escape)
                    {
                    currentState = STATE_MainMenu;
                    } // Back to menu on Escape
                    else if(e.key.code==Keyboard::Q)
                    {
                    window.close();
                    } 
                    }
                    break;

            } 
        } 
        if (currentState==STATE_Playing)
        {
        if (!gameActive)
        {
        //Record the final time 
        finalTime = static_cast<int>(gameClock.getElapsedTime().asSeconds());
        // Determine score to submit and winner (if multiplayer)
        int scoreToSubmit = currentScoreP1;
                if (isMultiplayer)
                {
                    if(currentScoreP1>currentScoreP2)
                    {
                    winner=1;
                    scoreToSubmit=currentScoreP1;
                    }
                    else if(currentScoreP2>currentScoreP1)
                    {
                    winner=2;
                    scoreToSubmit = currentScoreP2;
                    }
                     else{
                        winner = 0;
                        scoreToSubmit = currentScoreP1; 
                        }
                } else
                {
                    winner = 0;
                    scoreToSubmit = currentScoreP1;
                }

                // Update scoreboard with the relevant score and time
                bool justMadeTop5 = updateScoreboard(scoreToSubmit, finalTime); // updateScoreboard returns true if it's #1
                if (justMadeTop5) { // Requirement asks to save if score makes top 5 - updateScoreboard modifies the array if it does.
                                    // We save *immediately* only if it's the new #1 for the highlighting feature.
                                    // Consider saving if *any* change occurred in top 5? For now, matches highlight trigger.
                    newHighScore = true; // Set flag for highlighting
                    saveScoreboard(); // Save immediately if the #1 score changed
                } else {
                    newHighScore = false;
                    // Optional: Check if the score *did* make the top 5 (even if not #1) and save anyway?
                    // bool scoreIsInTop5 = false;
                    // for(int i=0; i<MAX_SCORES_ON_BOARD; ++i) { if(topScores[i].score == scoreToSubmit && topScores[i].timeTaken == finalTime) { scoreIsInTop5 = true; break; } }
                    // if(scoreIsInTop5) saveScoreboard(); // Save even if not #1 but made the list
                }


                currentState = STATE_GameOver; // Switch state

                // --- Setup Game Over Screen Text ---
                std::string finalScoreStr;
                if(isMultiplayer) { // Show both scores for multiplayer
                    finalScoreStr = "P1: " + intToString(currentScoreP1) + " | P2: " + intToString(currentScoreP2);
                } else { // Show single score for single player
                    finalScoreStr = "Final Score: " + intToString(currentScoreP1);
                }

                finalScoreText.setString(finalScoreStr);
                // Recenter the final score text (especially important if multiplayer string is wider)
                FloatRect finalRect = finalScoreText.getLocalBounds();
                finalScoreText.setOrigin(finalRect.left + finalRect.width / 2.0f, finalRect.top + finalRect.height / 2.0f);
                finalScoreText.setPosition(static_cast<float>(WINDOW_WIDTH) / 2.0f, WINDOW_HEIGHT * 0.5f);


                if (newHighScore) {
                     finalScoreText.setFillColor(Color::Yellow); // Highlight new high score
                     winnerText.setString("New High Score!");
                     winnerText.setFillColor(Color::Yellow);
                } else {
                     finalScoreText.setFillColor(Color::White);
                     // Display winner only if multiplayer and no new high score
                     if(isMultiplayer){
                         if(winner == 1) { winnerText.setString("Player 1 Wins!"); winnerText.setFillColor(Color(0, 150, 255)); } // P1 Blue
                         else if (winner == 2) { winnerText.setString("Player 2 Wins!"); winnerText.setFillColor(Color(255, 150, 0)); } // P2 Orange
                         else { winnerText.setString("It's a Draw!"); winnerText.setFillColor(Color::White); }
                     } else {
                         winnerText.setString(""); // No winner text for single player (unless high score)
                     }
                }
                // Center winner text
                FloatRect winnerRect = winnerText.getLocalBounds();
                winnerText.setOrigin(winnerRect.left + winnerRect.width / 2.0f, winnerRect.top + winnerRect.height / 2.0f);
                winnerText.setPosition(static_cast<float>(WINDOW_WIDTH) / 2.0f, WINDOW_HEIGHT * 0.58f);


                continue; // IMPORTANT: Skip rest of Playing state logic for this frame after switching to GameOver
            } // End Game Over Transition

            // --- If game is still active, continue with updates ---
            float elapsed = gameClock.getElapsedTime().asSeconds(); // Requirement 4a: Track total game time

            // Update Player Movement Timers
            playerMoveTimer += dt;
            if(isMultiplayer) player2MoveTimer += dt;

            // Freeze Timer Update (Requirement 5d / 7e)
            if (isFrozen) {
                freezeTimer -= dt;
                if (freezeTimer <= 0.0f) {
                    isFrozen = false; // Unfreeze
                    freezeTimer = 0.0f;
                }
            }

            // Enemy Speed Increase (Requirement 4b)
            int currentInterval = static_cast<int>(elapsed / 20.0f); // Check which 20s interval we are in
            if (currentInterval > speedIncreaseCounter) {
                speedIncreaseCounter = currentInterval; // Update counter to avoid multiple increases per interval
                globalEnemySpeed += SPEED_INCREMENT_PER_INTERVAL; // Increase speed

                // Continuous Mode Enemy Spawn (Requirement 2) - Do this in the same 20s interval check
                if (isContinuousMode) {
                    if (enemyCount < MAX_ENEMIES) {
                        // Add up to 2 enemies, respecting MAX_ENEMIES limit
                        int enemiesToAdd = custom_min_int(2, MAX_ENEMIES - enemyCount);
                        for (int i = 0; i < enemiesToAdd; ++i) {
                           if (enemyCount < MAX_ENEMIES) { // Double check array bounds just in case
                                enemies[enemyCount] = Enemy(); // Add new enemy using constructor
                                enemyCount++;
                           }
                        }
                        
                    }
                } // End continuous spawn check
            } // End 20s interval check block


            //START: Enemy Pattern Switching Logic
            // Enemy Pattern Switching (Requirement 4c) - Happens once after 30s in all modes
             if (elapsed >= 30.0f && !switchPattern) {
                 switchPattern = true; // Flag to ensure this only happens once per game
                 // Calculate half based on the CURRENT enemy count AT 30 seconds.
                 int enemiesToSwitch = enemyCount / 2;
                 // If there are no enemies to switch (e.g., enemyCount is 0 or 1), skip the rest
                 if (enemiesToSwitch > 0) {
                     // Calculate how many should ideally become ZigZag (Pattern 1)
                     // This aims for roughly half of the *switched* enemies.
                     int zigZagTargetCount = enemiesToSwitch / 2; // Integer division handles odd counts
                     int switchedCount = 0; // How many have been switched total so far
                     int assignedZigZag = 0; // How many have been assigned ZigZag specifically

                     // Iterate through *all* enemies (up to current count) to find the ones currently linear
                     for (int i = 0; i < enemyCount; ++i) {
                         // Only switch if the enemy is currently Linear (0) AND we haven't switched enough yet
                         if (enemies[i].patternType == 0 && switchedCount < enemiesToSwitch) {
                             int newPattern;

                             // Decide the new pattern: Prioritize assigning ZigZag up to its target count.
                             // If the target for ZigZag is met, assign Circular to the rest.
                             if (assignedZigZag < zigZagTargetCount) {
                                 newPattern = 1; // Assign ZigZag (Pattern 1)
                                 assignedZigZag++;
                             } else {
                                 newPattern = 2; // Assign Circular (Pattern 2)
                             }

                             // Apply the new pattern to the enemy
                             enemies[i].patternType = newPattern;

                             // If the chosen pattern is Circular, initialize its specific properties
                             if (newPattern == 2) { // If switched to Circular (Pattern 2)
                                enemies[i].centerX = enemies[i].x; // Start circle centered on current pos
                                enemies[i].centerY = enemies[i].y;
                                enemies[i].radius = 60.0f + static_cast<float>(rand() % 40); // Assign random radius (60-99)
                                enemies[i].angle = static_cast<float>(rand()) / static_cast<float>(RAND_MAX) * 2.0f * static_cast<float>(pi); // Random start angle
                                // Clamp center away from walls to avoid immediate issues
                                enemies[i].centerX = custom_max_float(static_cast<float>(ts*2), custom_min_float(static_cast<float>(N - 2) * ts, enemies[i].centerX));
                                enemies[i].centerY = custom_max_float(static_cast<float>(ts*2), custom_min_float(static_cast<float>(M - 2) * ts, enemies[i].centerY));
                             }

                             switchedCount++; // Increment the total count of switched enemies
                         } // End if enemy is linear and needs switching

                         // Optimization: If we've switched the required number, exit the loop early
                         if (switchedCount >= enemiesToSwitch) {
                             break;
                         }

                     } // End for loop iterating through enemies
                 } // End if (enemiesToSwitch > 0)
             } // End pattern switching block
             // --- END: Enemy Pattern Switching Logic ---


            // --- Player 1 Movement Logic ---
            // Process move if not frozen, timer allows, and direction is set
             if (playerMoveTimer >= playerMoveDelay && (playerDX != 0 || playerDY != 0)) {
                 playerMoveTimer = 0.0f; // Reset timer immediately to prevent rapid multi-moves if logic takes time

                 int nx = playerX + playerDX; // Calculate next X grid coordinate
                 int ny = playerY + playerDY; // Calculate next Y grid coordinate

                 // 1. Check Boundary Collision (Moving outside grid)
                 if (nx < 0 || nx >= N || ny < 0 || ny >= M) {
                     if (playerIsDrawing) { gameActive = false; } // Die if hit boundary while drawing trail
                     playerDX = 0; playerDY = 0; // Stop at boundary if just moving along the wall
                 }
                 // 2. Check Player 2 Collision (Multiplayer Only) - Requirement 7a, 7c
                 else if (isMultiplayer && nx == player2X && ny == player2Y) {
                     if (playerIsDrawing && player2IsDrawing) { gameActive = false; } // Rule 7a: Both drawing head-on = both die
                     else if (playerIsDrawing && !player2IsDrawing) { gameActive = false; } // Rule 7c: P1 drawing hits idle P2 = P1 dies
                     // Case: !playerIsDrawing && player2IsDrawing handled by P2's logic (P2 dies)
                     // Case: !playerIsDrawing && !player2IsDrawing = Just block P1's move, P1 stops
                     playerDX = 0; playerDY = 0; // Stop P1 movement in collision cases (except mutual death where game ends anyway)
                 }
                 // 3. Check Grid Cell Content / Trail Collision
                 else {
                     int nextCell = grid[ny][nx]; // Get the value of the cell P1 is moving into
                     if (nextCell == PLAYER1_TRAIL) { // Hit own trail
                          if(playerIsDrawing) { gameActive = false; } // Die only if currently drawing the trail
                          else { /* Allow moving over own old trail? Or stop? */ playerDX = 0; playerDY = 0;} // Stop if bumped into old trail segment
                     } else if (isMultiplayer && nextCell == PLAYER2_TRAIL) { // Hit P2's trail - Requirement 7b
                         gameActive = false; // Always die if hitting other player's active trail
                     } else if (nextCell == 0) { // Move into empty space (0)
                         if (!playerIsDrawing) {
                             moveCount++; // Count move start (shared counter) - Requirement 3
                             playerIsDrawing = true; // Start drawing a trail
                         }
                         grid[playerY][playerX] = PLAYER1_TRAIL; // Leave trail marker at OLD position *before* moving
                         playerX = nx; playerY = ny; // Update player's grid position
                         // Note: Trail is left *behind* the player.
                     } else if (nextCell == 1) { // Hit wall (1)
                         if (playerIsDrawing) {
                             grid[playerY][playerX] = PLAYER1_TRAIL; // Leave final trail segment before filling
                             performFill(1); // Complete the area fill (pass P1's ID)
                             // performFill now sets playerIsDrawing = false and stops DX/DY
                         } else {
                             // If not drawing, just stop movement when hitting a wall
                             playerDX = 0; playerDY = 0;
                         }
                         // Move the player onto the wall segment they hit (important for fill logic start point)
                         playerX = nx; playerY = ny;
                     }
                 }
                 // playerMoveTimer = 0.0f; // Reset timer after move attempt/action - Moved to start of block
             } // End P1 Movement


             // --- Player 2 Movement Logic (Mirrors P1, only if multiplayer) ---
              if (isMultiplayer && !isFrozen && player2MoveTimer >= playerMoveDelay && (player2DX != 0 || player2DY != 0)) {
                 player2MoveTimer = 0.0f; // Reset timer

                 int nx = player2X + player2DX;
                 int ny = player2Y + player2DY;

                 // 1. Check Boundary Collision
                 if (nx < 0 || nx >= N || ny < 0 || ny >= M) {
                     if (player2IsDrawing) { gameActive = false; }
                     player2DX = 0; player2DY = 0;
                 }
                 // 2. Check Player 1 Collision (Multiplayer) - Requirement 7a, 7c
                 else if (nx == playerX && ny == playerY) {
                     if (player2IsDrawing && playerIsDrawing) { gameActive = false; } // Rule 7a: Both drawing head-on
                     else if (player2IsDrawing && !playerIsDrawing) { gameActive = false; } // Rule 7c: P2 drawing hits idle P1 = P2 dies
                     // Case: !player2IsDrawing && playerIsDrawing handled by P1's logic (P1 dies)
                     // Case: Idle/Idle = Block P2's move
                     player2DX = 0; player2DY = 0; // Stop P2
                 }
                 // 3. Check Grid Cell Content / Trail Collision
                 else {
                     int nextCell = grid[ny][nx];
                     if (nextCell == PLAYER2_TRAIL) { // Hit own trail
                          if(player2IsDrawing) { gameActive = false; }
                          else { player2DX = 0; player2DY = 0;} // Stop if hitting old trail
                     } else if (nextCell == PLAYER1_TRAIL) { // Hit P1's trail - Requirement 7b
                         gameActive = false; // Always die hitting other's trail
                     } else if (nextCell == 0) { // Move into empty space
                         if (!player2IsDrawing) {
                             moveCount++; // Shared Counter (counts total starts)
                             player2IsDrawing = true;
                         }
                         grid[player2Y][player2X] = PLAYER2_TRAIL; // Leave P2 trail at old position
                         player2X = nx; player2Y = ny; // Update position
                     } else if (nextCell == 1) { // Hit wall
                         if (player2IsDrawing) {
                            grid[player2Y][player2X] = PLAYER2_TRAIL; // Leave final trail segment
                            performFill(2); // Fill area (pass P2's ID)
                         } else {
                            player2DX = 0; player2DY = 0; // Stop if not drawing
                         }
                         player2X = nx; player2Y = ny; // Move onto wall
                     }
                 }
                 // player2MoveTimer = 0.0f; // Reset timer - Moved to start
             } // End P2 Movement


            // --- Enemy Movement ---
            // Move enemies only if the game is not frozen
            if (!isFrozen) {
                for (int i = 0; i < enemyCount; ++i) {
                    enemies[i].move(); // Call the move method for each enemy
                }
            }

            // --- Enemy vs Trail Collision Check ---
            // Check if any enemy moved onto a player trail AFTER enemy movement
            if (gameActive && !isFrozen) { // Don't check if game already ended this frame or if frozen
                for (int i = 0; i < enemyCount; ++i) {
                    int ex = static_cast<int>(enemies[i].x / ts); // Enemy's current grid X
                    int ey = static_cast<int>(enemies[i].y / ts); // Enemy's current grid Y

                    // Check bounds first to prevent accessing grid[-1][...] etc.
                    if (ex >= 0 && ex < N && ey >= 0 && ey < M) {
                        int cell = grid[ey][ex]; // Get the grid value at the enemy's position
                        // Check if enemy is on P1's trail OR (if multiplayer) on P2's trail
                        if (cell == PLAYER1_TRAIL || (isMultiplayer && cell == PLAYER2_TRAIL)) {
                            gameActive = false; // Enemy hit an active trail, game over!
                            // Note: In multiplayer, this ends the game for both players as per simplified rules.
                            break; // Found a collision, no need to check other enemies this frame
                        }
                    }
                }
            } // End Enemy vs Trail check

            // --- Update UI Text Strings ---
            timeText.setString("Time: " + intToString(static_cast<int>(elapsed)) + "s");
            moveText.setString("Moves: " + intToString(moveCount));

            if (isMultiplayer) {
                scoreTextP1.setString("P1 Score: " + intToString(currentScoreP1));
                // Show freeze count and ACTIVE status if frozen
                powerUpTextP1.setString("P1 Freeze: " + intToString(freezePowerUpsP1) + (isFrozen ? " ACTIVE" : ""));
                scoreTextP2.setString("P2 Score: " + intToString(currentScoreP2));
                powerUpTextP2.setString("P2 Freeze: " + intToString(freezePowerUpsP2) + (isFrozen ? " ACTIVE" : ""));

                // Recenter P2 text dynamically in case score/powerup string width changes
                FloatRect p2ScoreBoundsNew = scoreTextP2.getLocalBounds(); scoreTextP2.setOrigin(p2ScoreBoundsNew.left + p2ScoreBoundsNew.width, p2ScoreBoundsNew.top); scoreTextP2.setPosition(WINDOW_WIDTH - 5.0f, 5.0f);
                FloatRect p2PowerBoundsNew = powerUpTextP2.getLocalBounds(); powerUpTextP2.setOrigin(p2PowerBoundsNew.left + p2PowerBoundsNew.width, p2PowerBoundsNew.top); powerUpTextP2.setPosition(WINDOW_WIDTH - 5.0f, 80.0f);

                // Set color based on freeze state globally (both texts show blue if active)
                Color freezeColor = isFrozen ? Color::Blue : Color::Cyan;
                powerUpTextP1.setFillColor(freezeColor);
                powerUpTextP2.setFillColor(freezeColor);

            } else { // Single Player UI
                scoreText.setString("Score: " + intToString(currentScoreP1)); // P1 score is the main score
                // Show remaining time for freeze effect using ceiling for countdown
                 powerUpText.setString("Freeze: " + intToString(freezePowerUpsP1) +
                                       (isFrozen ? " ACTIVE ("+ intToString(static_cast<int>(std::ceil(freezeTimer)))+"s)" : ""));
                powerUpText.setFillColor(isFrozen ? Color::Blue : Color::Cyan);
            }


        } // End if(currentState == STATE_Playing) Logic Block

        // --- ==================== ---
        // ---      DRAWING         ---
        // --- ==================== ---
        window.clear(Color::Black); // Clear previous frame

        // Draw background first, so everything else is on top
        window.draw(sBackground);

        // Draw elements based on the current game state
        switch (currentState) {
            case STATE_MainMenu: {
                Color hoverColor = Color::Yellow;
                Color defaultColor = Color::White;
                // Highlight menu items on mouse hover
                startSinglePlayerText.setFillColor(startSinglePlayerText.getGlobalBounds().contains(mouseWorldPos) ? hoverColor : defaultColor);
                startMultiplayerText.setFillColor(startMultiplayerText.getGlobalBounds().contains(mouseWorldPos) ? hoverColor : defaultColor);
                scoreboardText.setFillColor(scoreboardText.getGlobalBounds().contains(mouseWorldPos) ? hoverColor : defaultColor);
                exitText.setFillColor(exitText.getGlobalBounds().contains(mouseWorldPos) ? hoverColor : defaultColor);

                window.draw(titleText);
                window.draw(startSinglePlayerText);
                window.draw(startMultiplayerText);
                window.draw(scoreboardText);
                window.draw(exitText);
            } break; // MainMenu Drawing

            case STATE_LevelSelect: {
                Color hoverColor = Color::Yellow;
                Color defaultColor = Color::White;
                // Highlight level options on hover
                easyText.setFillColor(easyText.getGlobalBounds().contains(mouseWorldPos) ? hoverColor : defaultColor);
                mediumText.setFillColor(mediumText.getGlobalBounds().contains(mouseWorldPos) ? hoverColor : defaultColor);
                hardText.setFillColor(hardText.getGlobalBounds().contains(mouseWorldPos) ? hoverColor : defaultColor);
                continuousText.setFillColor(continuousText.getGlobalBounds().contains(mouseWorldPos) ? hoverColor : defaultColor);
                levelBackText.setFillColor(levelBackText.getGlobalBounds().contains(mouseWorldPos) ? hoverColor : defaultColor);

                window.draw(levelTitleText);
                window.draw(easyText);
                window.draw(mediumText);
                window.draw(hardText);
                window.draw(continuousText);
                window.draw(levelBackText);
            } break; // LevelSelect Drawing

            case STATE_Scoreboard: {
                window.draw(scoreboardTitleText);
                // Update and draw each score line
                for (int i = 0; i < MAX_SCORES_ON_BOARD; ++i) {
                    // Format the string for each line, show "---" if score is 0 or less
                    scoreLines[i].setString(topScores[i].score > 0 ?
                        intToString(i + 1) + ". Score: " + intToString(topScores[i].score) + " Time: " + intToString(topScores[i].timeTaken) + "s" :
                        intToString(i + 1) + ". ---");
                    window.draw(scoreLines[i]);
                }
                // Highlight back button on hover
                scoreboardBackText.setFillColor(scoreboardBackText.getGlobalBounds().contains(mouseWorldPos) ? Color::Yellow : Color::White);
                window.draw(scoreboardBackText);
            } break; // Scoreboard Drawing

            case STATE_Playing: 
            // Draw the active game field, players, enemies, UI
            Killed.play();
            
            case STATE_GameOver: // Draw the final game state *before* overlaying the Game Over UI
            {
                
                // --- Draw Grid (Walls and Trails) ---
                for (int i = 0; i < M; i++) {
                    for (int j = 0; j < N; j++) {
                        int cell = grid[i][j];
                        // Select the correct tile graphic based on the grid value
                        if (cell == 1) sTile.setTextureRect(IntRect(0, 0, ts, ts));         // Wall Tile (Red Square in default tiles.png)
                        else if (cell == PLAYER1_TRAIL) sTile.setTextureRect(IntRect(54, 0, ts, ts)); // P1 Trail Tile (Blue Square)
                        else if (isMultiplayer && cell == PLAYER2_TRAIL) sTile.setTextureRect(IntRect(72, 0, ts, ts)); // P2 Trail Tile (Yellow Square)
                        else continue; // Skip empty cells (0) or temporary markers (-1, -2)

                        sTile.setPosition(static_cast<float>(j * ts), static_cast<float>(i * ts));
                        window.draw(sTile);
                    }
                }

                // --- Draw Player 1 ---
                sTile.setTextureRect(IntRect(36, 0, ts, ts)); // P1 Sprite (Green Square)
                sTile.setPosition(static_cast<float>(playerX * ts), static_cast<float>(playerY * ts));
                window.draw(sTile);

                // --- Draw Player 2 (if multiplayer and on screen) ---
                if (isMultiplayer && player2X >= 0 && player2Y >= 0) { // Check if P2 is validly positioned
                    sPlayer2.setTextureRect(IntRect(18, 0, ts, ts)); // P2 Sprite (Different Red Square)
                    sPlayer2.setPosition(static_cast<float>(player2X * ts), static_cast<float>(player2Y * ts));
                    window.draw(sPlayer2);
                }

                // --- Draw Enemies ---
                // Rotate enemies slightly each frame if playing and not frozen
                float rotationAmount = (currentState == STATE_Playing && !isFrozen) ? 180.0f * dt : 0.0f; // Rotate 180 degrees/sec
                if(currentState == STATE_GameOver){
                     sEnemy.setRotation(0); // Ensure rotation is reset on game over screen
                     rotationAmount = 0.0f; // Prevent rotation calculation
                     
                 }

                for (int i = 0; i < enemyCount; ++i) {
                    sEnemy.setPosition(enemies[i].x, enemies[i].y);
                    if (rotationAmount != 0.0f) { sEnemy.rotate(rotationAmount); } // Apply rotation if calculated
                    window.draw(sEnemy);
                }
                

                // --- Draw UI Elements ---
                window.draw(timeText);
                window.draw(moveText);
                // Draw appropriate score/powerup text based on mode
                if (isMultiplayer) {
                     window.draw(scoreTextP1);
                     window.draw(powerUpTextP1);
                     window.draw(scoreTextP2);
                     window.draw(powerUpTextP2);
                } else {
                     window.draw(scoreText);
                     window.draw(powerUpText);
                }


                // --- Draw Game Over Overlay if applicable ---
                // This block executes only when currentState is GameOver,
                // drawing the overlay on top of the final game state drawn above.
                if (currentState == STATE_GameOver) {
                    // Optional: Add a semi-transparent overlay rectangle first for better text visibility?
                    // RectangleShape overlay(Vector2f(WINDOW_WIDTH, WINDOW_HEIGHT));
                    // overlay.setFillColor(Color(0, 0, 0, 150)); // Semi-transparent black
                    // window.draw(overlay);

                    window.draw(sGameover); // "Game Over" image
                    window.draw(finalScoreText);
                    window.draw(winnerText);

                    // Highlight Game Over menu options on hover
                    Color hoverColor = Color::Yellow;
                    Color defaultColor = Color::White;
                    restartText.setFillColor(restartText.getGlobalBounds().contains(mouseWorldPos) ? hoverColor : defaultColor);
                    mainMenuText.setFillColor(mainMenuText.getGlobalBounds().contains(mouseWorldPos) ? hoverColor : defaultColor);
                    gameOverExitText.setFillColor(gameOverExitText.getGlobalBounds().contains(mouseWorldPos) ? hoverColor : defaultColor);

                    window.draw(restartText);
                    window.draw(mainMenuText);
                    window.draw(gameOverExitText);
                } // End Game Over overlay drawing

            } break; // End Playing/GameOver combined drawing case

        } // End drawing state switch

        window.display(); // Show the drawn frame
    } // End main game loop

    // Optional: Save scoreboard on exit?
    // saveScoreboard(); // Could save scores here regardless of whether the last game made the list

    return 0; // Indicate successful execution
} // End main function