#ifdef _WIN32
#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "Ws2_32.lib")
typedef SOCKET socket_t;
#define CLOSESOCKET closesocket
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
typedef int socket_t;
#define INVALID_SOCKET (-1)
#define SOCKET_ERROR (-1)
#define CLOSESOCKET close
#endif
#include <cstdlib>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <queue>
#include <stack>
#include <algorithm>
#include <map>
#include <cctype>
using namespace std;

const int N=8, INF=1000000000;
int PORT = 8080;
const string LOC[N]={"City Center","University","Main Hospital","Shopping Mall","Airport","Bus Station","Police Station","Railway Station"};

string lowerText(string s){ for(size_t i=0;i<s.size();++i)s[i]=(char)tolower((unsigned char)s[i]); return s; }
string jsonEscape(const string& s){string o;for(char c:s){if(c=='"'||c=='\\')o+='\\';if(c=='\n'){o+="\\n";continue;}if(c=='\r')continue;o+=c;}return o;}
string getString(const string& body,const string& key){
    string needle="\""+key+"\""; size_t p=body.find(needle); if(p==string::npos)return "";
    p=body.find(':',p); if(p==string::npos)return ""; p=body.find('"',p); if(p==string::npos)return "";
    size_t e=body.find('"',p+1); if(e==string::npos)return ""; return body.substr(p+1,e-p-1);
}
int getInt(const string& body,const string& key,int fallback=0){
    string needle="\""+key+"\"";size_t p=body.find(needle);if(p==string::npos)return fallback;
    p=body.find(':',p);if(p==string::npos)return fallback; ++p;while(p<body.size()&&isspace((unsigned char)body[p]))++p;
    try{return stoi(body.substr(p));}catch(...){return fallback;}
}
string jsonMessage(const string& msg,bool ok=true){return string("{\"ok\":")+(ok?"true":"false")+",\"message\":\""+jsonEscape(msg)+"\"}";}

// Graph adjacency list + Dijkstra, BFS, DFS
class CityGraph{
    struct Edge{int to,w;Edge* next;};
    Edge* head[N];
public:
    CityGraph(){for(int i=0;i<N;i++)head[i]=NULL;
        add(0,1,4);add(0,2,3);add(0,3,5);add(1,2,2);add(1,5,6);add(2,6,4);add(3,4,8);add(3,5,3);add(4,7,5);add(5,7,4);add(6,7,7);}
    void add(int a,int b,int w){Edge*x=new Edge{b,w,head[a]};head[a]=x;Edge*y=new Edge{a,w,head[b]};head[b]=y;}
    string mapJson(){ostringstream o;o<<"{\"locations\":[";for(int i=0;i<N;i++){if(i)o<<",";o<<"{\"id\":"<<i<<",\"name\":\""<<LOC[i]<<"\"}";}o<<"],\"roads\":[";
        bool first=true;for(int i=0;i<N;i++)for(Edge*e=head[i];e;e=e->next)if(i<e->to){if(!first)o<<",";first=false;o<<"{\"from\":"<<i<<",\"to\":"<<e->to<<",\"distance\":"<<e->w<<"}";}o<<"]}";return o.str();}
    string route(int s,int d){if(s<0||s>=N||d<0||d>=N)return "{\"ok\":false,\"message\":\"Invalid location.\"}";
        int dist[N],par[N];bool used[N]={false};for(int i=0;i<N;i++){dist[i]=INF;par[i]=-1;}dist[s]=0;
        for(int k=0;k<N;k++){int u=-1;for(int i=0;i<N;i++)if(!used[i]&&(u==-1||dist[i]<dist[u]))u=i;if(u==-1||dist[u]==INF)break;used[u]=true;
            for(Edge*e=head[u];e;e=e->next)if(!used[e->to]&&dist[u]+e->w<dist[e->to]){dist[e->to]=dist[u]+e->w;par[e->to]=u;}}
        if(dist[d]==INF)return "{\"ok\":false,\"message\":\"No route found.\"}";
        vector<int> path;for(int x=d;x!=-1;x=par[x])path.push_back(x);reverse(path.begin(),path.end());
        ostringstream o;o<<"{\"ok\":true,\"distance\":"<<dist[d]<<",\"path\":[";for(size_t i=0;i<path.size();i++){if(i)o<<",";o<<"{\"id\":"<<path[i]<<",\"name\":\""<<LOC[path[i]]<<"\"}";}o<<"]}";return o.str();}
    string traverse(int start,bool bfs){if(start<0||start>=N)return "[]";bool seen[N]={false};vector<int> order;
        if(bfs){queue<int>q;q.push(start);seen[start]=true;while(!q.empty()){int u=q.front();q.pop();order.push_back(u);for(Edge*e=head[u];e;e=e->next)if(!seen[e->to])seen[e->to]=true,q.push(e->to);}}
        else{stack<int>st;st.push(start);while(!st.empty()){int u=st.top();st.pop();if(seen[u])continue;seen[u]=true;order.push_back(u);vector<int> ns;for(Edge*e=head[u];e;e=e->next)if(!seen[e->to])ns.push_back(e->to);for(int i=(int)ns.size()-1;i>=0;i--)st.push(ns[i]);}}
        ostringstream o;o<<"[";for(size_t i=0;i<order.size();i++){if(i)o<<",";o<<"\""<<LOC[order[i]]<<"\"";}o<<"]";return o.str();}
    ~CityGraph(){for(int i=0;i<N;i++)while(head[i]){Edge*t=head[i];head[i]=head[i]->next;delete t;}}
};

// Singly linked list for reports
class Reports{
    struct Node{int id;string location,type,details;Node*next;};Node*head;int nextId;
public:
    Reports():head(NULL),nextId(1){load();}
    void add(string loc,string type,string details){Node*n=new Node{nextId++,loc,type,details,NULL};if(!head)head=n;else{Node*t=head;while(t->next)t=t->next;t->next=n;}save();}
    string all(){ostringstream o;o<<"[";Node*t=head;bool first=true;while(t){if(!first)o<<",";first=false;o<<"{\"id\":"<<t->id<<",\"location\":\""<<jsonEscape(t->location)<<"\",\"type\":\""<<jsonEscape(t->type)<<"\",\"details\":\""<<jsonEscape(t->details)<<"\"}";t=t->next;}o<<"]";return o.str();}
    void save(){ofstream f("data/reports.txt");for(Node*t=head;t;t=t->next)f<<t->id<<"|"<<t->location<<"|"<<t->type<<"|"<<t->details<<"\n";}
    void load(){ifstream f("data/reports.txt");string line;while(getline(f,line)){stringstream ss(line);string a,b,c,d;if(getline(ss,a,'|')&&getline(ss,b,'|')&&getline(ss,c,'|')&&getline(ss,d)){int id=atoi(a.c_str());Node*n=new Node{id,b,c,d,NULL};if(!head)head=n;else{Node*t=head;while(t->next)t=t->next;t->next=n;}nextId=max(nextId,id+1);}}}
    ~Reports(){while(head){Node*t=head;head=head->next;delete t;}}
};

// Doubly linked list for navigation history; stack stores undo actions
class History{
    struct Node{string route;Node*prev,*next;};Node*head,*tail;stack<string> undo;
public:
    History():head(NULL),tail(NULL){}
    void add(string s){Node*n=new Node{s,tail,NULL};if(tail)tail->next=n;else head=n;tail=n;undo.push(s);}
    bool undoLast(){if(!tail)return false;Node*t=tail;tail=tail->prev;if(tail)tail->next=NULL;else head=NULL;delete t;if(!undo.empty())undo.pop();return true;}
    string all(){ostringstream o;o<<"[";Node*t=head;bool first=true;while(t){if(!first)o<<",";first=false;o<<"\""<<jsonEscape(t->route)<<"\"";t=t->next;}o<<"]";return o.str();}
};

// Circular linked list for traffic signals
class Signals{
    struct Node{string name;Node*next;};Node*head,*current;
public:
    Signals():head(NULL),current(NULL){add("City Center Signal");add("University Signal");add("Hospital Signal");add("Market Signal");}
    void add(string s){Node*n=new Node{s,NULL};if(!head){head=current=n;n->next=n;}else{Node*t=head;while(t->next!=head)t=t->next;t->next=n;n->next=head;}}
    string advance(){if(!current)return "";current=current->next;return current->name;}
    string currentName(){return current?current->name:"";}
    ~Signals(){if(!head)return;Node*t=head->next;while(t!=head){Node*n=t->next;delete t;t=n;}delete head;}
};

// Queue for normal vehicles
class VehicleQueue{
    struct V{string number,type;};V a[200];int front,rear,count;
public:
    VehicleQueue():front(0),rear(-1),count(0){}
    bool add(string n,string t){if(count==200)return false;rear=(rear+1)%200;a[rear]={n,t};count++;return true;}
    string serve(){if(!count)return "";string s=a[front].number+" ("+a[front].type+")";front=(front+1)%200;count--;return s;}
    string all(){ostringstream o;o<<"[";for(int i=0;i<count;i++){if(i)o<<",";V&v=a[(front+i)%200];o<<"{\"number\":\""<<jsonEscape(v.number)<<"\",\"type\":\""<<jsonEscape(v.type)<<"\"}";}o<<"]";return o.str();}
};

// Binary heap priority queue for emergency vehicles
class EmergencyHeap{
    struct E{string number,type;int priority;};E a[200];int count;
    void swapE(int x,int y){E t=a[x];a[x]=a[y];a[y]=t;}
    void up(int i){while(i>0){int p=(i-1)/2;if(a[p].priority>=a[i].priority)break;swapE(p,i);i=p;}}
    void down(int i){while(true){int l=2*i+1,r=l+1,b=i;if(l<count&&a[l].priority>a[b].priority)b=l;if(r<count&&a[r].priority>a[b].priority)b=r;if(b==i)break;swapE(i,b);i=b;}}
public:
        EmergencyHeap():count(0){}
    bool add(string no,string type,int p){if(count>=200||p<1||p>3)return false;a[count]={no,type,p};up(count);count++;return true;}
    string serve(){if(!count)return "";E e=a[0];a[0]=a[count-1];count--;if(count)down(0);return e.number+" ("+e.type+")";}
    string all(){ostringstream o;o<<"[";for(int i=0;i<count;i++){if(i)o<<",";o<<"{\"number\":\""<<jsonEscape(a[i].number)<<"\",\"type\":\""<<jsonEscape(a[i].type)<<"\",\"priority\":"<<a[i].priority<<"}";}o<<"]";return o.str();}
};

// BST for location IDs
class LocationBST{
    struct Node{int id;string name;Node*l,*r;};Node*root;
    Node*insert(Node*t,int id,string name){if(!t)return new Node{id,name,NULL,NULL};if(id<t->id)t->l=insert(t->l,id,name);else if(id>t->id)t->r=insert(t->r,id,name);return t;}
    Node*find(Node*t,int id){if(!t||t->id==id)return t;return id<t->id?find(t->l,id):find(t->r,id);}
    void walk(Node*t,ostringstream&o,bool&first){if(!t)return;walk(t->l,o,first);if(!first)o<<",";first=false;o<<"{\"id\":"<<t->id<<",\"name\":\""<<t->name<<"\"}";walk(t->r,o,first);}
public:
    LocationBST():root(NULL){for(int i=0;i<N;i++)root=insert(root,i+1,LOC[i]);}
    string search(int id){Node*t=find(root,id);if(!t)return "{\"ok\":false,\"message\":\"Location ID not found.\"}";return "{\"ok\":true,\"id\":"+to_string(t->id)+",\"name\":\""+t->name+"\"}";}
    string all(){ostringstream o;o<<"[";bool f=true;walk(root,o,f);o<<"]";return o.str();}
};

// Hash table with separate chaining for location names
class LocationHash{
    struct Node{string key;int id;Node*next;};Node*table[17];
    int hash(string s){unsigned h=0;for(char c:s)h=h*31+(unsigned char)c;return h%17;}
public:
    LocationHash(){for(int i=0;i<17;i++)table[i]=NULL;for(int i=0;i<N;i++){int h=hash(LOC[i]);table[h]=new Node{LOC[i],i+1,table[h]};}}
    string search(string key){for(Node*t=table[hash(key)];t;t=t->next)if(t->key==key)return "{\"ok\":true,\"id\":"+to_string(t->id)+",\"name\":\""+t->key+"\"}";return "{\"ok\":false,\"message\":\"Location not found. Use exact spelling.\"}";}
    ~LocationHash(){for(int i=0;i<17;i++)while(table[i]){Node*t=table[i];table[i]=t->next;delete t;}}
};

CityGraph graphData;Reports reportsData;History historyData;Signals signalData;VehicleQueue vehiclesData;EmergencyHeap emergencyData;LocationBST bstData;LocationHash hashData;

string contentType(string path){if(path.size()>=5&&path.substr(path.size()-5)==".html")return "text/html";if(path.size()>=4&&path.substr(path.size()-4)==".css")return "text/css";if(path.size()>=3&&path.substr(path.size()-3)==".js")return "application/javascript";return "text/plain";}
string readFile(string path){ifstream f(path.c_str(),ios::binary);if(!f)return "";ostringstream s;s<<f.rdbuf();return s.str();}
string response(string body,string type="application/json",int status=200){string label=status==200?"OK":status==404?"Not Found":"Bad Request";ostringstream o;o<<"HTTP/1.1 "<<status<<" "<<label<<"\r\nContent-Type: "<<type<<"; charset=utf-8\r\nAccess-Control-Allow-Origin: *\r\nAccess-Control-Allow-Headers: Content-Type\r\nAccess-Control-Allow-Methods: GET, POST, OPTIONS\r\nContent-Length: "<<body.size()<<"\r\nConnection: close\r\n\r\n"<<body;return o.str();}
string handle(string method,string path,string body){
    if(method=="OPTIONS")return response("","text/plain");
    if(path=="/api/health")return response("{\"ok\":true,\"service\":\"Smart City C++ Backend\"}");
    if(path=="/api/map")return response(graphData.mapJson());
    if(path=="/api/locations")return response(graphData.mapJson());
    if(path=="/api/route"&&method=="POST"){int s=getInt(body,"start",-1),d=getInt(body,"destination",-1);string r=graphData.route(s,d);if(r.find("\"ok\":true")!=string::npos){string name=LOC[s]+" to "+LOC[d];historyData.add(name);}return response(r);}
    if(path=="/api/traverse"&&method=="POST"){int s=getInt(body,"start",0);string type=getString(body,"type");return response("{\"ok\":true,\"order\":"+graphData.traverse(s,type=="bfs")+"}");}
    if(path=="/api/reports"&&method=="GET")return response(reportsData.all());
    if(path=="/api/reports"&&method=="POST"){string l=getString(body,"location"),t=getString(body,"type"),d=getString(body,"details");if(l.empty()||t.empty())return response(jsonMessage("Location and issue type are required.",false), "application/json",400);reportsData.add(l,t,d);return response(jsonMessage("Road issue report saved."));}
    if(path=="/api/history"&&method=="GET")return response(historyData.all());
    if(path=="/api/history/undo"&&method=="POST"){bool ok=historyData.undoLast();return response(jsonMessage(ok?"Last navigation removed.":"There is no history to undo.",ok));}
    if(path=="/api/traffic"&&method=="GET")return response(vehiclesData.all());
    if(path=="/api/traffic/add"&&method=="POST"){bool ok=vehiclesData.add(getString(body,"number"),getString(body,"type"));return response(jsonMessage(ok?"Vehicle added to queue.":"Vehicle queue is full.",ok));}
    if(path=="/api/traffic/serve"&&method=="POST"){string v=vehiclesData.serve();return response(jsonMessage(v.empty()?"No vehicles waiting.":"Vehicle passed: "+v,!v.empty()));}
    if(path=="/api/emergency"&&method=="GET")return response(emergencyData.all());
    if(path=="/api/emergency/add"&&method=="POST"){bool ok=emergencyData.add(getString(body,"number"),getString(body,"type"),getInt(body,"priority",1));return response(jsonMessage(ok?"Emergency vehicle added.":"Invalid priority or queue full.",ok));}
    if(path=="/api/emergency/serve"&&method=="POST"){string v=emergencyData.serve();return response(jsonMessage(v.empty()?"No emergency vehicles waiting.":"Priority vehicle served: "+v,!v.empty()));}
    if(path=="/api/signals"&&method=="GET")return response("{\"current\":\""+jsonEscape(signalData.currentName())+"\"}");
    if(path=="/api/signals/next"&&method=="POST")return response("{\"current\":\""+jsonEscape(signalData.advance())+"\"}");
    if(path=="/api/bst"&&method=="GET")return response(bstData.all());
    if(path=="/api/bst/search"&&method=="POST")return response(bstData.search(getInt(body,"id",-1)));
    if(path=="/api/hash/search"&&method=="POST")return response(hashData.search(getString(body,"name")));
    if(path=="/api/sort"&&method=="GET"){vector<string>v(LOC,LOC+N);sort(v.begin(),v.end());ostringstream o;o<<"[";for(int i=0;i<N;i++){if(i)o<<",";o<<"\""<<v[i]<<"\"";}o<<"]";return response(o.str());}
    if(path=="/api/binary-search"&&method=="POST"){string target=getString(body,"name");vector<string>v(LOC,LOC+N);sort(v.begin(),v.end());int lo=0,hi=N-1,found=-1;while(lo<=hi){int mid=(lo+hi)/2;if(v[mid]==target){found=mid;break;}if(v[mid]<target)lo=mid+1;else hi=mid-1;}if(found<0)return response("{\"ok\":false,\"message\":\"Location not found in sorted array.\"}");return response("{\"ok\":true,\"name\":\""+jsonEscape(v[found])+"\",\"position\":"+to_string(found+1)+"}");}
    if(path=="/"||path=="/index.html")path="/index.html";
    if(path.find("/api/")==0)return response(jsonMessage("API endpoint not found.",false),"application/json",404);
    string file=readFile("public"+path);if(file.empty())return response("File not found. Keep the public folder beside the backend executable.","text/plain",404);
    return response(file,contentType(path));
}

int main(){
    const char* envPort = getenv("PORT");
if (envPort) PORT = atoi(envPort);
#ifdef _WIN32
    WSADATA wsa;if(WSAStartup(MAKEWORD(2,2),&wsa)!=0){cerr<<"Winsock startup failed.\n";return 1;}
#endif
    socket_t server=socket(AF_INET,SOCK_STREAM,0);if(server==INVALID_SOCKET){cerr<<"Could not create server socket.\n";return 1;}
    int opt=1;
#ifdef _WIN32
    setsockopt(server,SOL_SOCKET,SO_REUSEADDR,(const char*)&opt,sizeof(opt));
#else
    setsockopt(server,SOL_SOCKET,SO_REUSEADDR,&opt,sizeof(opt));
#endif
    sockaddr_in addr;memset(&addr,0,sizeof(addr));addr.sin_family=AF_INET;addr.sin_addr.s_addr=INADDR_ANY;addr.sin_port=htons(PORT);
    if(bind(server,(sockaddr*)&addr,sizeof(addr))==SOCKET_ERROR||listen(server,10)==SOCKET_ERROR){cerr<<"Could not bind port "<<PORT<<". Is it already in use?\n";CLOSESOCKET(server);return 1;}
    cout<<"Smart City C++ backend running at http://localhost:"<<PORT<<"\nPress Ctrl+C to stop.\n";
    while(true){socket_t client=accept(server,NULL,NULL);if(client==INVALID_SOCKET)continue;
        char buffer[8192];string request;int received;
        do{received=(int)recv(client,buffer,sizeof(buffer),0);if(received>0){request.append(buffer,received);if(request.find("\r\n\r\n")!=string::npos)break;}}while(received>0&&request.size()<65536);
        size_t split=request.find("\r\n\r\n");string header=request.substr(0,split),body=split==string::npos?"":request.substr(split+4);
        stringstream hs(header);string method,path,version;hs>>method>>path>>version;
        size_t cl=header.find("Content-Length:");if(cl!=string::npos){int len=atoi(header.c_str()+cl+15);while((int)body.size()<len){received=(int)recv(client,buffer,sizeof(buffer),0);if(received<=0)break;body.append(buffer,received);}}
        string result=handle(method,path,body);send(client,result.c_str(),(int)result.size(),0);CLOSESOCKET(client);
    }
    CLOSESOCKET(server);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
