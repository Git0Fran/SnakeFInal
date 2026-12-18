#include <vector>
#include "Node.h"

// NOTE TO AMIR:
// I seem incapable of typing or saying DIJKSTRA, so whenever you see Disco method, i'm refering to it.



// FINAL PROJECT
//	// Normalm moe player cotrolled
// Poer up fruit makes Ai control the noodle boy
// The hotzones cost 1 ro 5 and Ai uses the Disco methof to find the cheapest path to the next fruit




using namespace std;

//-------------------------------------------------------------------------------------------------------------------------
//MY "GLOBAL" SETTINGS
const int NODE_SIZE_IN_PIXELS = 30; // node size
const int UI_BAR_HEIGHT_IN_PIXELS = 70; // space on top of the window for score, timer and legend
const int AI_MODE_DURATION_IN_SECONDS = 10;
const int HIGHEST_TRAVERSAL_COST = 5; // integer costs ranging from 1 to 5
const int GRID_NODES_PER_HOTZONE = 150; // one hotzone for every 150 nodes of the grid
const int STARTING_SNAKE_LENGTH = 3;
const int POWER_UP_SPAWN_ONE_IN_THIS_MANY = 3; // after a normal fruit is eaten, 1 in 3 chance of a power up show up
//---------------------------------------------------------------------------------------------------------------------



class Snake2
{
public:

	// GRID SIZE--------------------------------------------------------
	// can change while playing, see after
	int numberOfRows = 20;
	int numberOfColumns = 40;
	//------------------------------------------------------------
	vector<vector<Node>> gridOfNodes; // 2D vector of all my nodes on the screen


	// FOR WINDOW AND GAME LOOP
	void Main();
	void StartNewGame(); // first game, restart, resize
	void UpdateGameFrame(); // this happens every frame


	//---> CHANGE GRID SIZE -----------------------------------------
	void ChangeGridSize(int newNumberOfRows, int newNumberOfColumns);


	// ----> CREATES HOTZONES
	void CreateHotzones();


	// FRUIT RELATED
	void SpawnFruitOnRandomFreeNode(int fruitTypeToSpawn); // NORMAL FRUIT or POWER_UP FRUIT
	bool isPowerUpFruitOnGrid = false;


	// PLAYER INPUT RELATED STUFF
	void HandlePlayerInput();


	// SNAKE RELATED STUFF-----------------------------------------------------------------------------------
	vector<Node*> snakeBodyNodes; // snakeBodyNodes[0] is the head(A snake is basically a noodle of nodes)

	//kinda like a list
	int lastDirectionRow = 0, lastDirectionColumn = 1; // direction the snake moved the last time
	int nextDirectionRow = 0, nextDirectionColumn = 1; // direction for the next move
	float secondsSinceLastSnakeMove = 0;
	float secondsBetweenSnakeMoves = 0.15f;
	//--------------------------------------------------------------------------------------------------------------


	//Game Stuff-------------------------------------------------------------------------------------
	int playerScore = 0;
	bool isGameOver = false;
	bool isGamePaused = false;

	void MoveSnakeOneStep();


	// AI POWER UP RELATES STUFF
	bool isAIModeActive = false; // false = Player mode |  true = AI mode
	float secondsLeftOfAIMode = 0;


	// AI PATHFINDING FUNCTIONS
	void AIChooseNextDirection();
	void FindCheapestPathWithDijkstra(Node* snakeHeadNode); // finds the cheapest path from the head to the cheapest fruit
	
	std::vector<Node*> GetUpDownLeftRightNeighbors(Node* nodeToGetNeighborsOf); // checks whats nearby

	std::vector<Node*> cheapestPathToTargetFruit; // the path that was found (does not include the head)
	int totalCostOfCheapestPath = 0;
	bool showPathInHumanMode = false; // show the path also when the player is playing


	//DRAWING FUCTIONS
	void DrawGridSnakeAndFruits();
	void DrawScoreModeAndLegend();

};