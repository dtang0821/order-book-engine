#pragma once

class Trade{
    public:
        Trade();
        Trade(int buyOrderId,
              int sellOrderId,
              double executionPrice,
              int quantity,
              long timestamp);

        int buyOrderId;
        int sellOrderId;
        double executionPrice;
        int quantity;
        long timestamp;
};
