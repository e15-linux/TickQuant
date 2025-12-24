OLD_DIR="$( pwd )"
echo $OLD_DIR
 
DIR="$(cd "$(dirname "$0")" && pwd)"
 
cd $DIR

./build_lib.sh  $*
./build_module.sh $*
./build_server.sh $*
./build_tools.sh $*
./build_strategy.sh $*

cd $OLD_DIR
