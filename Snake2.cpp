#include "Snake2.h"
#include "raylib.h"
#include <time.h>
#include <algorithm>
#include <iostream>
#include <cstdlib>



//-----------------------------------------------------------------------------------------------------------------
// WINDOW AND MAIN LOOP
// This main opens the raylib window and runs the game loop
// loop calls UpdateGameFrame 60 fps until window is closed.
//-----------------------------------------------------------------------------------------------------------------
void Snake2::Main()
{
	// size of snake game window on the laptop's screen.
	int windowWidth = numberOfColumns * NODE_SIZE_IN_PIXELS;
	int windowHeight = numberOfRows * NODE_SIZE_IN_PIXELS + UI_BAR_HEIGHT_IN_PIXELS;

	//window info
	InitWindow(windowWidth, windowHeight, "Snake Final - AI Snake");
	SetTargetFPS(60);

	SetRandomSeed(time(0)); // this seeds the time once instead of eveythime
	StartNewGame(); 

	//GAME STUFF
	while (!WindowShouldClose())
	{
		BeginDrawing();
		ClearBackground(RAYWHITE);
		UpdateGameFrame();
		EndDrawing();
	}


	CloseWindow();
}
//------------------------------------------------------------------------------------------------------------------






//-----------------------------------------------------------------------------------------------------------------
// STARTING A GAME
// Difined grid, hotzones, and the begginer snake, AND 1 GRUIT
// Triggered by:
// - program start
// - pressing R
// - when the grid gets resized.
//---------------------------------------------------------------------------------------------------
void Snake2::StartNewGame()
{
	// Game-over and restart functionality.
	// everything from the last game gets reset here ---------------------------
	gridOfNodes.clear();
	snakeBodyNodes.clear();
	cheapestPathToTargetFruit.clear();
	totalCostOfCheapestPath = 0;
	playerScore = 0;
	isGameOver = false;
	isGamePaused = false;
	secondsSinceLastSnakeMove = 0;
	isPowerUpFruitOnGrid = false;
	//------------------------------------------------------------------------------
	// 
	// 

	isAIModeActive = false; // game starts in the human-controlled mode
	secondsLeftOfAIMode = 0;

	// the grid is built from numberOfRows and numberOfColumns so any size works
	// 
	// populate the grid
	for (int rowIndex = 0; rowIndex < numberOfRows; rowIndex++)
	{
		vector<Node> rowOfNodes;

		// This mkes the UI bar height moves the grid under the score bar
		float yPos = UI_BAR_HEIGHT_IN_PIXELS + NODE_SIZE_IN_PIXELS * rowIndex; 
		
		// my whole grid
		for (int columnIndex = 0; columnIndex < numberOfColumns; columnIndex++)
		{
			float xPos = NODE_SIZE_IN_PIXELS * columnIndex;

			//create node
			Node node = Node(rowIndex, columnIndex, { xPos, yPos }, NODE_SIZE_IN_PIXELS);
			rowOfNodes.push_back(node);
		}
		gridOfNodes.push_back(rowOfNodes); // adds node to the vec
	}

	// CREATE HOTZONES IN HERE
	CreateHotzones();

	// the snake starts with 3 squares, starting to slide towards the right side
	int snakeHeadStartRow = numberOfRows / 2; // starts from middle
	int snakeHeadStartColumn = 5;

	for (int partNumber = 0; partNumber < STARTING_SNAKE_LENGTH; partNumber++)
	{
		Node* snakePartNode = &gridOfNodes[snakeHeadStartRow][snakeHeadStartColumn - partNumber];


	// That lays the snake out in a row, with the head on the right, since it starts moving right.


		snakePartNode->isBlockedBySnakeBody = true;// sets that node as rented
		snakeBodyNodes.push_back(snakePartNode); // first one is the head
	}

	lastDirectionRow = 0;
	lastDirectionColumn = 1;
	nextDirectionRow = 0;
	nextDirectionColumn = 1;

	SpawnFruitOnRandomFreeNode(NORMAL_FRUIT);
}
//------------------------------------------------------------------------------------------------------------------





//-----------------------------------------------------------------------------------------------------------------
//  rESIZING FRID
// 1, 2 and 3 pick keys et the grid size that affects The window
// When a new game starts (the hotzones are built again for the new size).
//----------------------------------------------------------------------------------
void Snake2::ChangeGridSize(int newNumberOfRows, int newNumberOfColumns)
{
	numberOfRows = newNumberOfRows;
	numberOfColumns = newNumberOfColumns;
	SetWindowSize(numberOfColumns * NODE_SIZE_IN_PIXELS, numberOfRows * NODE_SIZE_IN_PIXELS + UI_BAR_HEIGHT_IN_PIXELS);
	StartNewGame(); // the costs and colors are made again for the new grid(they always match)
}
//------------------------------------------------------------------------------------------------------------------





//---------------------------------------------------------------------------------------------
// WEIGHTED GRID AND HOTZONES
// - Every node has a traversalCost (1 to 5). Normal ones cost 1
// - hotzone are diamonds whcih the the center costs 5 and every step away from the center costs 1 less.
//-----------------------------------------------------------------------------------------------------------------
void Snake2::CreateHotzones()
{
	// bigger grid = more hotzones
	int numberOfHotzones = numberOfRows * numberOfColumns / GRID_NODES_PER_HOTZONE;


	if (numberOfHotzones < 1) numberOfHotzones = 1;



	for (int hotzoneNumber = 0; hotzoneNumber < numberOfHotzones; hotzoneNumber++)
	{
		int hotzoneCenterRow = GetRandomValue(0, numberOfRows - 1);
		int hotzoneCenterColumn = GetRandomValue(0, numberOfColumns - 1);

		// This checks every node for how far is it from the center
		for (int rowIndex = 0; rowIndex < numberOfRows; rowIndex++)
		{
			for (int columnIndex = 0; columnIndex < numberOfColumns; columnIndex++)
			{
				// only up/down/left/right steps
				int distanceFromHotzoneCenter = abs(rowIndex - hotzoneCenterRow) + abs(columnIndex - hotzoneCenterColumn);

				//SETTING COST BASED ON POS
				// 5 is the center and 1 less for every step away from the center
				int costFromThisHotzone = HIGHEST_TRAVERSAL_COST - distanceFromHotzoneCenter;

				// Cell costs must be stored as actual game data and used by the pathfinding algorithm:
				// the cost is saved inside the node (SetTraversalCost sets val and clr)


				// if two hotzones touch each other the bigger cost is what is set to
				if (costFromThisHotzone > gridOfNodes[rowIndex][columnIndex].traversalCost)
				{
					gridOfNodes[rowIndex][columnIndex].SetTraversalCost(costFromThisHotzone);
				}

			}//---------------
		}//------------------
	}//---------

}
//------------------------------------------------------------------------------------------------------------------









//-----------------------------------------------------------------------------------------------------------------
// FRUIT SPAWNING: Fruits are placed on a random node that dosent have snake part or fruit
//----------------------------------------------------------------------------------------------------------------
Node* findRandomNodeWithoutSnakeOrFruit(vector<vector<Node>>& gridOfNodes) // fed what exists rn
{
	int randomRow, randomColumn;

	do
	{
		randomRow = GetRandomValue(0, gridOfNodes.size() - 1);
		randomColumn = GetRandomValue(0, gridOfNodes[0].size() - 1);
	} while (gridOfNodes[randomRow][randomColumn].isBlockedBySnakeBody || gridOfNodes[randomRow][randomColumn].fruitTypeOnNode != NO_FRUIT);

	return &gridOfNodes[randomRow][randomColumn];
}

//- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - 

void Snake2::SpawnFruitOnRandomFreeNode(int fruitTypeToSpawn)
{
	// if there wasn't a free node findRandomNodeWithoutSnakeOrFruit would loop forever
	bool foundAFreeNode = false; // check befire

	for (int rowIndex = 0; rowIndex < gridOfNodes.size(); rowIndex++)// goes trhough all nodes
	{
		for (int columnIndex = 0; columnIndex < gridOfNodes[rowIndex].size(); columnIndex++)
		{
			if (!gridOfNodes[rowIndex][columnIndex].isBlockedBySnakeBody && gridOfNodes[rowIndex][columnIndex].fruitTypeOnNode == NO_FRUIT)
				foundAFreeNode = true;
		}


	}
	if (!foundAFreeNode) return;

	// Both regular fruit and a visually distinguishable power-up fruit can appear on the grid.
	// Fruits must not spawn on cells occupied by the snake.
	// the snake's nodes are isBlockedBySnakeBody: findRandomNodeWithoutSnakeOrFruit skips them
	Node* nodeForNewFruit = findRandomNodeWithoutSnakeOrFruit(gridOfNodes);
	nodeForNewFruit->fruitTypeOnNode = fruitTypeToSpawn;

	if (fruitTypeToSpawn == POWER_UP_FRUIT) isPowerUpFruitOnGrid = true;
	
		
}
//-----------------------------------------------------------------------------------------------------









//-----------------------------------------------------------------------------------------------------------------
// PLAYER INPUT
//-----------------------------------------------------------------------------------------------------------------
void Snake2::HandlePlayerInput()
{

	// Pressing R restarts the game
	if (IsKeyPressed(KEY_R)) StartNewGame();

	// Presensation stuff: 
	// - Space = pause 
	// - V = Shows dotted path
	if (IsKeyPressed(KEY_SPACE)) isGamePaused = !isGamePaused;
	if (IsKeyPressed(KEY_V)) showPathInHumanMode = !showPathInHumanMode;

	// Grid resizing
	if (IsKeyPressed(KEY_ONE)) ChangeGridSize(12, 24);
	if (IsKeyPressed(KEY_TWO)) ChangeGridSize(16, 32);
	if (IsKeyPressed(KEY_THREE)) ChangeGridSize(20, 40);

	// DEbug stuff. Spawns a Ai fruit to show it
	if (IsKeyPressed(KEY_P) && !isGameOver && !isPowerUpFruitOnGrid) SpawnFruitOnRandomFreeNode(POWER_UP_FRUIT);


	// the player cant control the snake while the AI is playing
	if (isAIModeActive) return;





	// SNAKE CONTROLLER -------------------------
	// the snake can't go the opposite way of where it is moving cuz it would bump into itself
	if ((IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) && lastDirectionRow != 1)
	{
		nextDirectionRow = -1;
		nextDirectionColumn = 0;
	}
	if ((IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) && lastDirectionRow != -1)
	{
		nextDirectionRow = 1;
		nextDirectionColumn = 0;
	}
	if ((IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) && lastDirectionColumn != 1)
	{
		nextDirectionRow = 0;
		nextDirectionColumn = -1;
	}
	if ((IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) && lastDirectionColumn != -1)
	{
		nextDirectionRow = 0;
		nextDirectionColumn = 1;
	}
}
//-------------------------------------------------------------------------------------------------------












//-----------------------------------------------------------------------------------------------------------------
// GAME LOOP | MODE SWITCHING | POWER UP TIMER
// UpdateGameFrame runs sequencially(FPS): input registers -> AI mode countdown -> then Ai moves the noodle
//-----------------------------------------------------------------------------------------------------------------
void Snake2::UpdateGameFrame()
{
	HandlePlayerInput(); 

	// WHEN THE GAmE IS RUNNING AND NOT PAUSED
	if (!isGameOver && !isGamePaused)
	{
		//IF AI MODE
		if (isAIModeActive)
		{
			// Use elapsed time rather than a fixed number of rendered frames to manage the duration.
			secondsLeftOfAIMode -= GetFrameTime(); // // GetFrameTime() is the time since the last frame in seconds


			//WHEN AI RUNS OUT
			if (secondsLeftOfAIMode <= 0)
			{
				// When the power-up expires the layer regains control
				// only the mode changes
				isAIModeActive = false;
				secondsLeftOfAIMode = 0;
				cheapestPathToTargetFruit.clear();
				nextDirectionRow = lastDirectionRow;
				nextDirectionColumn = lastDirectionColumn;
			}
		}

		// move the snake every second between snake moves seconds
		secondsSinceLastSnakeMove += GetFrameTime();
		if (secondsSinceLastSnakeMove >= secondsBetweenSnakeMoves)
		{
			secondsSinceLastSnakeMove = 0;
			MoveSnakeOneStep();
		}
	}



	//DRAW--------------------
	DrawGridSnakeAndFruits();
	DrawScoreModeAndLegend();
}
//-------------------------------------------------------------------------------














//-----------------------------------------------------------------------------------------------------------------
// SNAKE MOVEMENT | COLLISIONS | EATING FRUIT
// MoveSnakeOneStep happens once for every snake move:
//- if the AI is playing (or the route is shown) the cheapest path is calculated and the Ai picks the direction
//- the head moves and we check if it hit a wall or the snake's body
//- if there was a fruit the snake grows, otherwise the tail is removed(illusion of movement)
//-----------------------------------------------------------------------------------------------------------------
void Snake2::MoveSnakeOneStep()
{
	// Identify the current location of the snake's head and the location of its target fruit.
	Node* snakeHeadNode = snakeBodyNodes[0]; //// first node = snake head

	//AI MOVE----------------------------------------
	if (isAIModeActive || showPathInHumanMode)
	{
		FindCheapestPathWithDijkstra(snakeHeadNode);
	}
	else
	{
		cheapestPathToTargetFruit.clear();
		totalCostOfCheapestPath = 0;
	}

	if (isAIModeActive)
	{
		AIChooseNextDirection();
	}
		

	lastDirectionRow = nextDirectionRow;
	lastDirectionColumn = nextDirectionColumn;



	int newHeadRow = snakeHeadNode->gridRow + lastDirectionRow;
	int newHeadColumn = snakeHeadNode->gridColumn + lastDirectionColumn;

	// COLLISIONS 
	// Collision detection with the snake's body and the existing boundary rules of your class project.
	
	
	// DEATH CASE: hit the wall
	if (newHeadRow < 0 || newHeadRow >= numberOfRows || newHeadColumn < 0 || newHeadColumn >= numberOfColumns)
	{
		isGameOver = true;
		return;
	}

	Node* newHeadNode = &gridOfNodes[newHeadRow][newHeadColumn];

	// DEATH CASE: hit snake body
	if (newHeadNode->isBlockedBySnakeBody)
	{
		isGameOver = true;
		return;
	}





	// IN the player mode, the player can move through cells of any cost normally.
	// Cell costs must not change movement speed, score, or health.

	// the head moves to the new node
	snakeBodyNodes.insert(snakeBodyNodes.begin(), newHeadNode);
	newHeadNode->isBlockedBySnakeBody = true; //make it rented

	// NO FRUIT ON THE NODE
	if (newHeadNode->fruitTypeOnNode == NO_FRUIT)
	{
		// tail leves the node. 
		Node* tailNode = snakeBodyNodes.back();
		tailNode->isBlockedBySnakeBody = false; // not rented
		snakeBodyNodes.pop_back(); //ensure it stays the same size
	}
	else // FRUIT EATEN
	{
		// When a fruit is eaten, it dosent remove the tail, so it looks likes it has grown
		// ate a fruit, we dont remove the tail so the snake grows
		int eatenFruitType = newHeadNode->fruitTypeOnNode;
		newHeadNode->fruitTypeOnNode = NO_FRUIT;
		playerScore++;

		// Recalculate path
		cheapestPathToTargetFruit.clear();

		//POWER UP FRUIT
		if (eatenFruitType == POWER_UP_FRUIT)
		{
			//activate ai for 10 s
			isAIModeActive = true;
			secondsLeftOfAIMode = AI_MODE_DURATION_IN_SECONDS;
			isPowerUpFruitOnGrid = false;
		}
		else
		{
			// one new fruit appears once thelast one is easten
			SpawnFruitOnRandomFreeNode(NORMAL_FRUIT);

			// 1 in 3 chance for a power up, only if there isnt one already
			if (!isPowerUpFruitOnGrid && GetRandomValue(1, POWER_UP_SPAWN_ONE_IN_THIS_MANY) == 1)
			{
				SpawnFruitOnRandomFreeNode(POWER_UP_FRUIT);
			}
				
		}
	}
}
//-----------------------------------------------------------------------------------------------------
















//-----------------------------------------------------------------------------------------------------------------
// AI - CHOOSING THE DIRECTION
// The AI only uses the FIRST node of the path. The next step the path is calculated again.
// If there is no path it takes any free neighbor, and if there is none the snake crashes and dies
//-----------------------------------------------------------------------------------------------------------------
void Snake2::AIChooseNextDirection()
{
	Node* snakeHeadNode = snakeBodyNodes[0]; // head

	if (cheapestPathToTargetFruit.size() > 0)
	{
		// Execute only the next movement step from the newly calculated route before repeating the process.
		Node* firstNodeOfPath = cheapestPathToTargetFruit[0];
		nextDirectionRow = firstNodeOfPath->gridRow - snakeHeadNode->gridRow;
		nextDirectionColumn = firstNodeOfPath->gridColumn - snakeHeadNode->gridColumn;
		return;
	}

	// If no valid path to the target exists, the AI should attempt a legal, collision-free movement
	// if one is available, then replan on the next step.
	// no path to the fruit (the body is in the way), so just take any free neighbor
	for (Node* neighborNode : GetUpDownLeftRightNeighbors(snakeHeadNode))
	{
		if (!neighborNode->isBlockedBySnakeBody)
		{
			nextDirectionRow = neighborNode->gridRow - snakeHeadNode->gridRow;
			nextDirectionColumn = neighborNode->gridColumn - snakeHeadNode->gridColumn;
			return;
		}
	}
}
//------------------------------------------------------------------------------------------------------











//-----------------------------------------------------------------------------------------------------------------
// DIJKSTRA PATHFINDING
// Dijkstra: Each node has a fee to enter
//- keep a list of nodes to look at, and always take the one with the LOWEST total cost so far
//- for each neighbor: new total cost = my total cost + the neighbor's traversalCost
//- if that is cheaper than what the neighbor had before, save it and remember where we came from
//- when the list is empty, every node we can reach knows its cheapest total cost from the head
//- then we pick the cheapest fruit and walk back through previousNodeInPath to get the path
//-----------------------------------------------------------------------------------------------------------------
void Snake2::FindCheapestPathWithDijkstra(Node* snakeHeadNode)
{
	cheapestPathToTargetFruit.clear();
	totalCostOfCheapestPath = 0;

	// the last search left stuff on the nodes so we clean them first
	for (int rowIndex = 0; rowIndex < gridOfNodes.size(); rowIndex++)
	{
		for (int columnIndex = 0; columnIndex < gridOfNodes[rowIndex].size(); columnIndex++)
		{
			gridOfNodes[rowIndex][columnIndex].alreadyVisitedBySearch = false;
			gridOfNodes[rowIndex][columnIndex].previousNodeInPath = nullptr;
			gridOfNodes[rowIndex][columnIndex].totalCostFromSnakeHead = COST_NOT_CALCULATED_YET;
			gridOfNodes[rowIndex][columnIndex].stepsFromSnakeHead = -1;
		}
	}

	std::vector<Node*> nodesToLookAt;

	// The head is the starting cell.
	nodesToLookAt.push_back(snakeHeadNode);

	// For consistency, the cost of a movement step is the traversal cost of the cell the snake enters.
	// The starting cell is not included in the total route cost."
	// so the head starts with a total cost of 0
	snakeHeadNode->totalCostFromSnakeHead = 0;
	snakeHeadNode->stepsFromSnakeHead = 0;// start

	while (!nodesToLookAt.empty())
	{
		// Select a valid route with the lowest total traversal cost, not necessarily the fewest movement steps.
		// Dijkstra takes the smallest cst node
		int indexOfNodeWithSmallestTotalCost = 0;
		for (int listIndex = 1; listIndex < nodesToLookAt.size(); listIndex++)
		{
			if (nodesToLookAt[listIndex]->totalCostFromSnakeHead < nodesToLookAt[indexOfNodeWithSmallestTotalCost]->totalCostFromSnakeHead)
			{
				indexOfNodeWithSmallestTotalCost = listIndex;
			}
				
		}

		Node* nodeBeingLookedAt = nodesToLookAt[indexOfNodeWithSmallestTotalCost];
		nodesToLookAt.erase(nodesToLookAt.begin() + indexOfNodeWithSmallestTotalCost);

		if (nodeBeingLookedAt->alreadyVisitedBySearch) continue;// since we may have pushed it more than once

		nodeBeingLookedAt->alreadyVisitedBySearch = true;


		for (Node* neighborNode : GetUpDownLeftRightNeighbors(nodeBeingLookedAt))
		{
			// Use the snake's body, including its tail as an obstacle when planning a route.
			if (neighborNode->alreadyVisitedBySearch || neighborNode->isBlockedBySnakeBody) continue;

			// Account for the traversal cost of every cell along a candidate route."
			// In AI-controlled mode, the AI must use these costs when choosing its route."
			// cost of a step = traversalCost of the node we enter
			int totalCostThroughThisNeighbor = nodeBeingLookedAt->totalCostFromSnakeHead + neighborNode->traversalCost;




			if (totalCostThroughThisNeighbor < neighborNode->totalCostFromSnakeHead)
			{
				neighborNode->totalCostFromSnakeHead = totalCostThroughThisNeighbor;
				neighborNode->previousNodeInPath = nodeBeingLookedAt;
				neighborNode->stepsFromSnakeHead = nodeBeingLookedAt->stepsFromSnakeHead + 1;
				nodesToLookAt.push_back(neighborNode);
			}
		}
	}

	// If multiple fruits are present, you may decide how the AI selects its target, provided that it finds
	// a minimum-cost route to the selected target whenever one exists."
	// now every node we can reach has its cheapest total cost, so we pick the fruit that costs the least
	Node* targetFruitNode = nullptr;
	for (int rowIndex = 0; rowIndex < gridOfNodes.size(); rowIndex++)
	{
		for (int columnIndex = 0; columnIndex < gridOfNodes[rowIndex].size(); columnIndex++)
		{
			Node* nodeInGrid = &gridOfNodes[rowIndex][columnIndex];

			if (nodeInGrid->fruitTypeOnNode != NO_FRUIT && nodeInGrid->alreadyVisitedBySearch)
			{
				if (targetFruitNode == nullptr || nodeInGrid->totalCostFromSnakeHead < targetFruitNode->totalCostFromSnakeHead)
					targetFruitNode = nodeInGrid;
			}
		}
	}

	// Your game must not crash, freeze, or generate an invalid path.
	// if no fruit was reached there is no path (the snake's body is blocking), so we leave the path empty
	if (targetFruitNode == nullptr)
	{
		std::cout << "NO PATH FOUND" << std::endl;
		return;
	}

	totalCostOfCheapestPath = targetFruitNode->totalCostFromSnakeHead;

	// go back from the fruit to the head using previousNodeInPath
	Node* nodeWalkingBackToHead = targetFruitNode;
	while (nodeWalkingBackToHead != snakeHeadNode)
	{
		cheapestPathToTargetFruit.push_back(nodeWalkingBackToHead);
		nodeWalkingBackToHead = nodeWalkingBackToHead->previousNodeInPath;
	}

	std::reverse(cheapestPathToTargetFruit.begin(), cheapestPathToTargetFruit.end());
}
//-----------------------------------------------------------------------------------------------------









//-----------------------------------------------------------------------------------------------------------------
// NEIGHBORS MOVEMENT RULES - cardinal.
//-----------------------------------------------------------------------------------------------------------------
std::vector<Node*> Snake2::GetUpDownLeftRightNeighbors(Node* nodeToGetNeighborsOf)
{
	std::vector<Node*> neighborNodes;

	// bounderies od existing grid
	auto isWithinGrid = [&](int rowToCheck, int columnToCheck) -> bool
		{
			return rowToCheck >= 0 &&
				columnToCheck >= 0 &&
				rowToCheck < numberOfRows &&
				columnToCheck < numberOfColumns;
		};

	if (isWithinGrid(nodeToGetNeighborsOf->gridRow - 1, nodeToGetNeighborsOf->gridColumn)) neighborNodes.push_back(&gridOfNodes[nodeToGetNeighborsOf->gridRow - 1][nodeToGetNeighborsOf->gridColumn]);
	if (isWithinGrid(nodeToGetNeighborsOf->gridRow + 1, nodeToGetNeighborsOf->gridColumn)) neighborNodes.push_back(&gridOfNodes[nodeToGetNeighborsOf->gridRow + 1][nodeToGetNeighborsOf->gridColumn]);
	if (isWithinGrid(nodeToGetNeighborsOf->gridRow, nodeToGetNeighborsOf->gridColumn - 1)) neighborNodes.push_back(&gridOfNodes[nodeToGetNeighborsOf->gridRow][nodeToGetNeighborsOf->gridColumn - 1]);
	if (isWithinGrid(nodeToGetNeighborsOf->gridRow, nodeToGetNeighborsOf->gridColumn + 1)) neighborNodes.push_back(&gridOfNodes[nodeToGetNeighborsOf->gridRow][nodeToGetNeighborsOf->gridColumn + 1]);

	return neighborNodes;
}
//-----------------------------------------------------------------------------------------------------






//-----------------------------------------------------------------------------------------------------------------
// DRAWING
//-----------------------------------------------------------------------------------------------------------------
void Snake2::DrawGridSnakeAndFruits()
{
    //HOTZONES
	//draw each node
	for (int rowIndex = 0; rowIndex < gridOfNodes.size(); rowIndex++)
	{
		for (int columnIndex = 0; columnIndex < gridOfNodes[rowIndex].size(); columnIndex++)
		{
			gridOfNodes[rowIndex][columnIndex].DrawNode();
		}
	}

	// draws Ai path blue dots
	if (isAIModeActive || showPathInHumanMode)
	{
		for (int pathIndex = 0; pathIndex < cheapestPathToTargetFruit.size(); pathIndex++)
		{
			cheapestPathToTargetFruit[pathIndex]->DrawPathDot();
		}
	}

	
	// normal fruit = purple circle
	// power up fruit = blue circle with AI written
	for (int rowIndex = 0; rowIndex < gridOfNodes.size(); rowIndex++)
	{
		for (int columnIndex = 0; columnIndex < gridOfNodes[rowIndex].size(); columnIndex++)
		{
			Node* nodeInGrid = &gridOfNodes[rowIndex][columnIndex];
			int fruitCenterX = nodeInGrid->positionOnScreen.x + NODE_SIZE_IN_PIXELS / 2;
			int fruitCenterY = nodeInGrid->positionOnScreen.y + NODE_SIZE_IN_PIXELS / 2;

			// DRAW NORMA:
			if (nodeInGrid->fruitTypeOnNode == NORMAL_FRUIT)
			{
				DrawCircle(fruitCenterX, fruitCenterY, 11, PURPLE);
			}
			
			//DRAW AI F
			if (nodeInGrid->fruitTypeOnNode == POWER_UP_FRUIT)
			{
				DrawCircle(fruitCenterX, fruitCenterY, 13, BLUE);
				DrawCircleLines(fruitCenterX, fruitCenterY, 13, WHITE);
				DrawText("AI", fruitCenterX - 8, fruitCenterY - 7, 14, WHITE);
			}
		}
	}

	// snake changes color based on who is playing
	for (int partIndex = 0; partIndex < snakeBodyNodes.size(); partIndex++)
	{
		Color snakePartColor = GREEN;
		if (partIndex == 0) snakePartColor = DARKGREEN;

		if (isAIModeActive)
		{
			snakePartColor = Color{ 0, 190, 200, 255 };
			if (partIndex == 0) snakePartColor = Color{ 0, 110, 130, 255 };
		}

		DrawRectangle(snakeBodyNodes[partIndex]->positionOnScreen.x + 2, snakeBodyNodes[partIndex]->positionOnScreen.y + 2,NODE_SIZE_IN_PIXELS - 4, NODE_SIZE_IN_PIXELS - 4, snakePartColor);
	}
}







//DRAW BOARD
void Snake2::DrawScoreModeAndLegend()
{
	int windowWidthInPixels = numberOfColumns * NODE_SIZE_IN_PIXELS;

	DrawRectangle(0, 0, windowWidthInPixels, UI_BAR_HEIGHT_IN_PIXELS, LIGHTGRAY);

	// first line: score, mode, timer and route info

	// SCORE DISCPLAY
	DrawText(TextFormat("Score: %d", playerScore), 10, 6, 20, BLACK);

	// MODE DISPLAY: Display the current gameplay mode and a visible countdown showing the remaining duration of the power-up.
	if (isAIModeActive) DrawText(TextFormat("Mode: AI  %.1f s", secondsLeftOfAIMode), 150, 6, 20, BLUE);
	else DrawText("Mode: Human", 150, 6, 20, DARKGREEN);

	// the total cost of the route and how many steps it has (to show cheapest is not always shortest)
	if (cheapestPathToTargetFruit.size() > 0 && (isAIModeActive || showPathInHumanMode)) DrawText(TextFormat("Route cost: %d  Steps: %d", totalCostOfCheapestPath, (int)cheapestPathToTargetFruit.size()), 360, 6, 20, DARKBLUE);

	// Hotzones and their cost gradients must be visually identifiable. Use color, shading, intensity,
	// or other clear visual indicators, with a legend or another way to communicate the costs."
	int legendFirstSquareX = 55;
	int legendSpacingInPixels = 28;
	DrawText("Cost:", 10, 33, 16, BLACK);

	for (int costNumber = 1; costNumber <= HIGHEST_TRAVERSAL_COST; costNumber++)
	{
		Node legendSampleNode = Node(0, 0, { (float)(legendFirstSquareX + costNumber * legendSpacingInPixels), 30 }, 24);
		legendSampleNode.SetTraversalCost(costNumber);
		legendSampleNode.textShownOnNode = std::to_string(costNumber); // normal nodes have no number in the grid but here we want it
		legendSampleNode.DrawNode();
	}
	DrawText("= how much it costs to enter a node", legendFirstSquareX + (HIGHEST_TRAVERSAL_COST + 1) * legendSpacingInPixels + 5, 33, 16, BLACK);

	// DRAW CONTROLS GUIDES
	DrawText("Arrows/WASD move, R restart, 1-3 grid size, SPACE pause, V show route, P power up", 10, 54, 14, DARKGRAY);

	int middleOfGridY = UI_BAR_HEIGHT_IN_PIXELS + numberOfRows * NODE_SIZE_IN_PIXELS / 2;


	// PAUSE SCREEN
	if (isGamePaused) DrawText("PAUSED", windowWidthInPixels / 2 - MeasureText("PAUSED", 40) / 2, middleOfGridY - 20, 40, BLACK);



	// GAME OVER SCREEN
	if (isGameOver)
	{
		DrawRectangle(0, middleOfGridY - 45, windowWidthInPixels, 90, Fade(BLACK, 0.7f));

		const char* gameOverText = TextFormat("GAME OVER   Score: %d", playerScore);
		const char* restartText = "Press R to restart";
		DrawText(gameOverText, windowWidthInPixels / 2 - MeasureText(gameOverText, 30) / 2, middleOfGridY - 35, 30, WHITE);
		DrawText(restartText, windowWidthInPixels / 2 - MeasureText(restartText, 20) / 2, middleOfGridY + 10, 20, WHITE);
	}
}
//------------------------------------------------------------------------------------------------------