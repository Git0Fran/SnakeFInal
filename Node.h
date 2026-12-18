#include "raylib.h"
#include <string>

// NOTE TO AMIR:
// I seem incapable of typing or saying DIJKSTRA, so whenever you see Disco method, i'm refering to it.

// Types of fruit in map --------------
const int NO_FRUIT = 0;
const int NORMAL_FRUIT = 1;
const int POWER_UP_FRUIT = 2;
//------------------------------------------

// starting value of totalCostFromSnakeHead. It means "the search did not reach this node (yet)"
const int COST_NOT_CALCULATED_YET = 999999;


//NODE----------------------------------------------------------------------------------
//  Node = 1 grid square
//  grid = 2D vector of Nodes
// - Every Node remembers their own cost, fruit and pathfinding data
struct Node
{
    // position of the node within the frid
    int gridRow, gridColumn;
    Vector2 positionOnScreen;
    float sizeInPixels; // nodesize= NODE_SIZE_IN_PIXELS x NODE_SIZE_IN_PIXELS (these are in SNake2.h)


    // Cost of SNAKE getting into one node(how much it costas for the snake to rent the node for the time being)
    int traversalCost = 1; // 1 = normal, 2 to 5 = hotzone means its a hotzone node
    
    // NODE AESTHETICS
    Color costFillColor = BLACK; // regular node clr
    Color outlineColor = DARKGRAY;
    std::string textShownOnNode = ""; // shows node cost(only on hotzone ones)


    //What this node has(startes  with nehures)
    bool isBlockedBySnakeBody = false; // true when a part of the snake IS on this node
    int fruitTypeOnNode = NO_FRUIT; // no fruit by default.


    // PATHFNDNG STUFF DIJKSTRA  MEHTOD
    bool alreadyVisitedBySearch = false; //VIsited this node or not
    Node* previousNodeInPath = nullptr; //node that led to this node in the path finding, whichever one that the sanke was in
    int stepsFromSnakeHead = -1; // how many moves from the head to this node

    // DEBT of Whole snake: this is the total of all the costs of the nodes entered from the head to this node
    int totalCostFromSnakeHead = COST_NOT_CALCULATED_YET; 



    //INIT--------------------------------------------------------------------------------------
    // row, column, position, size
    Node(int rowInGrid, int columnInGrid, Vector2 positionInPixels, float nodeSizeInPixels)
    {
        gridRow = rowInGrid;
        gridColumn = columnInGrid;
        positionOnScreen = positionInPixels;
        sizeInPixels = nodeSizeInPixels;
    }
    //------------------------------------------------------------------------------------------------


    // sets the cost and color of a node(inclusing the hotszone ones)
    void SetTraversalCost(int newTraversalCost)
    {
        traversalCost = newTraversalCost; // this updates acording to the snake movement

        // this is the rainbow shenenigans on the map(red, oranges, whites and all)
        if (traversalCost == 1) costFillColor = RAYWHITE;
        if (traversalCost == 2) costFillColor = Color{ 255, 240, 160, 255 };
        if (traversalCost == 3) costFillColor = Color{ 255, 205, 110, 255 };
        if (traversalCost == 4) costFillColor = Color{ 255, 150, 70, 255 };
        if (traversalCost == 5) costFillColor = Color{ 230, 70, 50, 255 };

        // FOR HOTZONE NODES: Put the ohisical number on the nde splot (for visuals )
        if (traversalCost > 1)
        {
            textShownOnNode = std::to_string(traversalCost);
        }
            
        else //(numbers don't show on the regular nodes)
        {
            textShownOnNode = "";
        }
           
    }


    // draws a dotted path(one per node) for the AI mode. in this case, it adds the dot on this specific node
    void DrawPathDot()
    {
        DrawCircle(positionOnScreen.x + sizeInPixels / 2, positionOnScreen.y + sizeInPixels / 2, 5, DARKBLUE);
    }


    //------------------------------------------------------------------------------------------------------
    // DRAWING------------------------------------------------------------------------------------------------------
    void DrawNode()
    {
        //draw phisical node
        DrawRectangle(positionOnScreen.x, positionOnScreen.y, sizeInPixels, sizeInPixels, costFillColor);

        //draws gray outline from a node(the grid when combined)
        DrawRectangleLines(positionOnScreen.x, positionOnScreen.y, sizeInPixels, sizeInPixels, outlineColor);




        //TEXT VARS
        int textHeightInPixels = 20;

     
        // PREPARE TEXT ON NODE
        int textWidthInPixels = MeasureText(textShownOnNode.c_str(), textHeightInPixels);
        //MeasureText(...) = raylib function that tells how many pixels wide a piece of text will be when drawn at a given font size.The code uses this width to center the number inside the node.
       //.c_str() converts it from a C++ std::string into older C style text that raylib's functions expect, since raylib doesn't accept std::string directly.
       // textHeightInPixels = font size.

        // //DRAW THE ACTUAL NUMBERS
        DrawText(textShownOnNode.c_str(),
            positionOnScreen.x + sizeInPixels / 2 - textWidthInPixels / 2,
            positionOnScreen.y + sizeInPixels / 2 - textHeightInPixels / 2,
            textHeightInPixels,
            BLACK);
    }
};