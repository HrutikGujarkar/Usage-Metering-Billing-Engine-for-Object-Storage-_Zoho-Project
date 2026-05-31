# UML Class Diagram (Mermaid)

```mermaid
classDiagram
  direction LR

  class AppConfig {
    +string database_url
    +string data_dir
    +string jwt_secret
    +int port
    +set~string~ admin_usernames
    +static LoadFromEnvironment() AppConfig
  }

  class HttpServer {
    -AppConfig config
    -Router router
    +Run() void
  }

  class Router {
    -AuthMiddleware auth
    -AuthService authService
    -BucketService bucketService
    -ObjectService objectService
    -MeteringService meteringService
    -BillingService billingService
    +RegisterRoutes(Server&) void
  }

  class AuthMiddleware {
    +RequireUser(Request&) AuthContext
    +RequireAdmin(Request&) AuthContext
  }

  class AuthService {
    +Register(username,email,password) User
    +Login(username,password) string
  }

  class BucketService {
    +CreateBucket(userId,name) Bucket
    +ListBuckets(userId) vector~Bucket~
  }

  class ObjectService {
    +Upload(userId,bucket,key,bytes) ObjectMetadata
    +Download(userId,bucket,key) FileDownload
    +Delete(userId,bucket,key) void
    +List(userId,bucket) vector~ObjectMetadata~
  }

  class MeteringService {
    +RecordUsage(userId,op,bytes) void
    +GetSummary(userId,from,to) UsageSummary
    +GetCurrentStorageMb(userId) double
  }

  class BillingService {
    +GenerateMonthlyBill(userId,month) Bill
    +GenerateForAllUsers(month) int
  }

  class UserRepository
  class BucketRepository
  class ObjectRepository
  class UsageRepository
  class BillRepository

  AuthService --> UserRepository
  BucketService --> BucketRepository
  ObjectService --> BucketRepository
  ObjectService --> ObjectRepository
  ObjectService --> UsageRepository
  MeteringService --> UsageRepository
  BillingService --> UsageRepository
  BillingService --> BillRepository
  BillingService --> ObjectRepository

  HttpServer --> Router
  Router --> AuthMiddleware
  Router --> AuthService
  Router --> BucketService
  Router --> ObjectService
  Router --> MeteringService
  Router --> BillingService

  Router --> AppConfig
  HttpServer --> AppConfig
```
