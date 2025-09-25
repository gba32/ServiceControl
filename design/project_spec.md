# PROJECT DESIGN

## Main Components
* Main Server
* Clients
* Services
* Images
* Volumes
* Networks

## Main Server
### Functionalities
- [ ] Must be able to register and manage clients
- [ ] Must be able to register and manage services
- [ ] Must be able to create and manage volumes
- [ ] Must force SSL
- [ ] Must maintain a session table for current users
- [ ] Must enforce a strict permissions system for volume access

- [ ] Must be able to create direct connections between clients 

## Client
<p style="color: red;">MIGHT NOT NEED TO BE A CLASS</p>

### Components
* Name - String
* SessionID - String
* Roles

### Functionalities
- [ ] Must be authenticated using a session token
- [ ] Session tokens must have an expiration date
- [ ] Must be able to create and manage services based off permissions
- [ ] Must be able to create and manage clients based off permission levels
- [ ] Must be able to create and manage roles based off permission levels

## Services 
### Components
* Id - String
* CreationDate - Date
* State - enum
* Images - List of Images
* Volumes - List of Volumes


### Functionalities
- [ ] Must be able to be deployed remotely
- [ ] Must be assigned usable volumes and networks
- [ ] Must have an accessible log

