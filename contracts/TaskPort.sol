// SPDX-License-Identifier: MIT
pragma solidity 0.8.28;

contract TaskPort {
    enum Stage { Ready, Funded, Working, Submitted, Disputed, Finished, Cancelled }

    address public immutable client;
    address public immutable worker;
    address public immutable judge;
    uint256 public immutable price;
    string public title;
    string public delivery;
    string public reason;
    Stage public stage;
    uint256 public deadline;
    mapping(address => uint256) public credit;

    event Changed(Stage stage, address indexed actor, uint256 deadline);
    event Allocated(uint256 clientWei, uint256 workerWei);
    event Withdrawn(address indexed recipient, uint256 amount);

    constructor(address a, address b, address c, string memory name, uint256 amount) {
        require(a != address(0) && b != address(0) && c != address(0), "Zero address");
        require(a != b && b != c && a != c, "Same role");
        require(bytes(name).length > 0 && bytes(name).length <= 100, "Bad title");
        require(amount > 0 && amount <= 1000 ether, "Bad price");
        client = a;
        worker = b;
        judge = c;
        title = name;
        price = amount;
    }

    modifier only(address who) {
        require(msg.sender == who, "Wrong role");
        _;
    }

    modifier at(Stage expected) {
        require(stage == expected, "Wrong stage");
        _;
    }

    function change(Stage next, uint256 until) private {
        stage = next;
        deadline = until;
        emit Changed(next, msg.sender, until);
    }

    function fund() external payable only(client) at(Stage.Ready) {
        require(msg.value == price, "Wrong amount");
        change(Stage.Funded, 0);
    }

    function cancel() external only(client) at(Stage.Funded) {
        settle(0, Stage.Cancelled);
    }

    function accept() external only(worker) at(Stage.Funded) {
        change(Stage.Working, block.timestamp + 3 days);
    }

    function submit(string calldata proof) external only(worker) at(Stage.Working) {
        require(block.timestamp < deadline, "Too late");
        require(bytes(proof).length > 0 && bytes(proof).length <= 200, "Bad proof");
        delivery = proof;
        change(Stage.Submitted, block.timestamp + 2 days);
    }

    function approve() external only(client) at(Stage.Submitted) {
        settle(price, Stage.Finished);
    }

    function dispute(string calldata note) external only(client) at(Stage.Submitted) {
        require(block.timestamp < deadline, "Too late");
        require(bytes(note).length > 0 && bytes(note).length <= 200, "Bad reason");
        reason = note;
        change(Stage.Disputed, block.timestamp + 7 days);
    }

    function resolve(uint256 percent) external only(judge) at(Stage.Disputed) {
        require(block.timestamp < deadline, "Too late");
        require(percent <= 100, "Bad percent");
        settle(price * percent / 100, Stage.Finished);
    }

    // Iš anksto sutartas sprendimas, kai tarpininkas neatsako.
    function closeDispute() external at(Stage.Disputed) {
        require(msg.sender == client || msg.sender == worker, "Wrong role");
        require(block.timestamp >= deadline, "Too early");
        settle(price / 2, Stage.Finished);
    }

    function refundLate() external only(client) at(Stage.Working) {
        require(block.timestamp >= deadline, "Too early");
        settle(0, Stage.Cancelled);
    }

    function claimLate() external only(worker) at(Stage.Submitted) {
        require(block.timestamp >= deadline, "Too early");
        settle(price, Stage.Finished);
    }

    // Likutis po sveikųjų skaičių dalybos atitenka užsakovui.
    function settle(uint256 workerPart, Stage end) private {
        credit[worker] = workerPart;
        credit[client] = price - workerPart;
        change(end, 0);
        emit Allocated(price - workerPart, workerPart);
    }

    function withdraw() external {
        uint256 amount = credit[msg.sender];
        require(amount > 0, "No credit");
        credit[msg.sender] = 0;
        (bool sent,) = payable(msg.sender).call{value: amount}("");
        require(sent, "Transfer failed");
        emit Withdrawn(msg.sender, amount);
    }
}
