namespace cpp demo

// Service for number exchange with password response
service MessageService {
    // Client sends a number, server responds with password
    string sendNumber(1: i32 number)
}
