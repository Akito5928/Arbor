#include "arbor/json/Json.h"
#include <charconv>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace arbor::json {
namespace { const Value kNull{}; }
bool Value::IsNull() const { return std::holds_alternative<std::nullptr_t>(value_); }
bool Value::IsBool() const { return std::holds_alternative<bool>(value_); }
bool Value::IsNumber() const { return std::holds_alternative<double>(value_); }
bool Value::IsString() const { return std::holds_alternative<std::string>(value_); }
bool Value::IsArray() const { return std::holds_alternative<Array>(value_); }
bool Value::IsObject() const { return std::holds_alternative<Object>(value_); }
bool Value::AsBool(bool f) const { if (auto p=std::get_if<bool>(&value_)) return *p; return f; }
double Value::AsNumber(double f) const { if (auto p=std::get_if<double>(&value_)) return *p; return f; }
std::string Value::AsString(std::string f) const { if (auto p=std::get_if<std::string>(&value_)) return *p; return f; }
const Value::Array& Value::AsArray() const { static const Array empty; if(auto p=std::get_if<Array>(&value_)) return *p; return empty; }
Value::Array& Value::AsArray() { if(!IsArray()) value_=Array{}; return std::get<Array>(value_); }
const Value::Object& Value::AsObject() const { static const Object empty; if(auto p=std::get_if<Object>(&value_)) return *p; return empty; }
Value::Object& Value::AsObject() { if(!IsObject()) value_=Object{}; return std::get<Object>(value_); }
const Value& Value::Get(std::string_view key) const { auto& o=AsObject(); auto i=o.find(key); return i==o.end()?kNull:i->second; }
Value& Value::operator[](std::string key) { return AsObject()[std::move(key)]; }
std::string Escape(std::string_view s) { std::ostringstream o; for(unsigned char c:s){ switch(c){case '"':o<<"\\\"";break;case '\\':o<<"\\\\";break;case '\b':o<<"\\b";break;case '\f':o<<"\\f";break;case '\n':o<<"\\n";break;case '\r':o<<"\\r";break;case '\t':o<<"\\t";break;default: if(c<0x20)o<<"\\u"<<std::hex<<std::setw(4)<<std::setfill('0')<<static_cast<int>(c);else o<<static_cast<char>(c);}} return o.str(); }
namespace {
class Parser {
public: explicit Parser(std::string_view s):s_(s){} ParseResult Run(){ if(s_.size()>1024*1024){Fail("JSON input exceeds 1 MiB");return {{},error_,0};} Skip(); auto v=ReadValue(); if(error_.empty()){Skip();if(pos_!=s_.size())Fail("Trailing characters");} return {std::move(v),error_,pos_}; }
private:
 void Skip(){while(pos_<s_.size()&&(s_[pos_]==' '||s_[pos_]=='\n'||s_[pos_]=='\r'||s_[pos_]=='\t'))++pos_;}
 void Fail(std::string e){if(error_.empty())error_=std::move(e);}
 bool Take(char c){Skip();if(pos_<s_.size()&&s_[pos_]==c){++pos_;return true;}return false;}
 Value ReadValue(){Skip();if(pos_>=s_.size()){Fail("Unexpected end");return{};} char c=s_[pos_];if(c=='{')return ReadObject();if(c=='[')return ReadArray();if(c=='"')return Value(ReadString());if(c=='t'&&Literal("true"))return Value(true);if(c=='f'&&Literal("false"))return Value(false);if(c=='n'&&Literal("null"))return Value();if(c=='-'||(c>='0'&&c<='9'))return ReadNumber();Fail("Unexpected token");return{};}
 bool Literal(std::string_view x){if(s_.substr(pos_,x.size())==x){pos_+=x.size();return true;}return false;}
 std::string ReadString(){std::string out;if(!Take('"')){Fail("Expected string");return out;}while(pos_<s_.size()){char c=s_[pos_++];if(c=='"')return out;if(static_cast<unsigned char>(c)<0x20){Fail("Control character in string");return out;}if(c!='\\'){out+=c;continue;}if(pos_>=s_.size()){Fail("Invalid escape");return out;}char e=s_[pos_++];switch(e){case '"':out+='"';break;case '\\':out+='\\';break;case '/':out+='/';break;case 'b':out+='\b';break;case 'f':out+='\f';break;case 'n':out+='\n';break;case 'r':out+='\r';break;case 't':out+='\t';break;case 'u':{if(pos_+4>s_.size()){Fail("Invalid unicode escape");return out;}unsigned code=0;for(int i=0;i<4;++i){char h=s_[pos_++];code*=16;if(h>='0'&&h<='9')code+=h-'0';else if(h>='a'&&h<='f')code+=h-'a'+10;else if(h>='A'&&h<='F')code+=h-'A'+10;else{Fail("Invalid unicode escape");return out;}}std::uint32_t cp=code;if(code>=0xD800&&code<=0xDBFF){if(pos_+6>s_.size()||s_[pos_]!='\\'||s_[pos_+1]!='u'){Fail("Missing low surrogate");return out;}pos_+=2;std::uint32_t low=0;for(int j=0;j<4;++j){char h=s_[pos_++];low*=16;if(h>='0'&&h<='9')low+=h-'0';else if(h>='a'&&h<='f')low+=h-'a'+10;else if(h>='A'&&h<='F')low+=h-'A'+10;else{Fail("Invalid low surrogate");return out;}}if(low<0xDC00||low>0xDFFF){Fail("Invalid low surrogate");return out;}cp=0x10000+((code-0xD800)<<10)+(low-0xDC00);}else if(code>=0xDC00&&code<=0xDFFF){Fail("Unexpected low surrogate");return out;}if(cp<0x80)out+=static_cast<char>(cp);else if(cp<0x800){out+=static_cast<char>(0xC0|(cp>>6));out+=static_cast<char>(0x80|(cp&63));}else if(cp<0x10000){out+=static_cast<char>(0xE0|(cp>>12));out+=static_cast<char>(0x80|((cp>>6)&63));out+=static_cast<char>(0x80|(cp&63));}else{out+=static_cast<char>(0xF0|(cp>>18));out+=static_cast<char>(0x80|((cp>>12)&63));out+=static_cast<char>(0x80|((cp>>6)&63));out+=static_cast<char>(0x80|(cp&63));}break;}default:Fail("Unknown escape");return out;}}Fail("Unterminated string");return out;}
 Value ReadNumber(){std::size_t start=pos_;if(s_[pos_]=='-')++pos_;if(pos_>=s_.size()){Fail("Invalid number");return{};}if(s_[pos_]=='0'){++pos_;if(pos_<s_.size()&&s_[pos_]>='0'&&s_[pos_]<='9'){Fail("Leading zero in number");return{};}}else if(s_[pos_]>='1'&&s_[pos_]<='9'){while(pos_<s_.size()&&s_[pos_]>='0'&&s_[pos_]<='9')++pos_;}else{Fail("Invalid number");return{};}if(pos_<s_.size()&&s_[pos_]=='.'){++pos_;const auto digits=pos_;while(pos_<s_.size()&&s_[pos_]>='0'&&s_[pos_]<='9')++pos_;if(pos_==digits){Fail("Missing fractional digits");return{};}}if(pos_<s_.size()&&(s_[pos_]=='e'||s_[pos_]=='E')){++pos_;if(pos_<s_.size()&&(s_[pos_]=='+'||s_[pos_]=='-'))++pos_;const auto digits=pos_;while(pos_<s_.size()&&s_[pos_]>='0'&&s_[pos_]<='9')++pos_;if(pos_==digits){Fail("Missing exponent digits");return{};}}double n{};try{n=std::stod(std::string(s_.substr(start,pos_-start)));}catch(...){Fail("Invalid number");}if(!std::isfinite(n))Fail("Non-finite number");return Value(n);}
 Value ReadArray(){if(++depth_>64){Fail("JSON nesting exceeds 64 levels");--depth_;return{};}Take('[');Value::Array a;Skip();if(Take(']')){--depth_;return a;}while(error_.empty()){a.push_back(ReadValue());Skip();if(Take(']')){--depth_;return a;}if(!Take(',')){Fail("Expected ',' in array");break;}}return a;}
 Value ReadObject(){if(++depth_>64){Fail("JSON nesting exceeds 64 levels");--depth_;return{};}Take('{');Value::Object o;Skip();if(Take('}')){--depth_;return o;}while(error_.empty()){Skip();if(pos_>=s_.size()||s_[pos_]!='"'){Fail("Expected object key");break;}auto k=ReadString();if(!Take(':')){Fail("Expected ':'");break;}auto v=ReadValue();if(!o.emplace(std::move(k),std::move(v)).second){Fail("Duplicate object key");break;}Skip();if(Take('}')){--depth_;return o;}if(!Take(',')){Fail("Expected ',' in object");break;}}return o;}
 std::string_view s_;std::size_t pos_{0};std::size_t depth_{0};std::string error_;
};
void Write(const Value& v,std::string& out){if(v.IsNull()){out+="null";return;}if(v.IsBool()){out+=v.AsBool()?"true":"false";return;}if(v.IsNumber()){std::ostringstream s;s<<std::setprecision(15)<<v.AsNumber();out+=s.str();return;}if(v.IsString()){out+='"';out+=Escape(v.AsString());out+='"';return;}if(v.IsArray()){out+='[';bool first=true;for(const auto& x:v.AsArray()){if(!first)out+=',';first=false;Write(x,out);}out+=']';return;}out+='{';bool first=true;for(const auto& [k,x]:v.AsObject()){if(!first)out+=',';first=false;out+='"';out+=Escape(k);out+="\":";Write(x,out);}out+='}';}
}
ParseResult Parse(std::string_view s){return Parser(s).Run();}
std::string Stringify(const Value& v){std::string out;Write(v,out);return out;}
}
