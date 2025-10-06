#!/usr/bin/bash

working_dir=""


do_operation(){

  local cur_dir=$1
  readarray -d "/" -t vv <<< $cur_dir

  local dir_name=${vv[ $(( ${#vv[@]} - 1 )) ]}

  temp=$(ls $cur_dir)
  readarray -d " " -t tempp <<< $temp

  for p in ${tempp[@]}
  do
    path="$cur_dir/$p"
    if [ -d $path ]; then
      do_operation $path
    fi
  done

  echo
  echo "in directory: $cur_dir"

  res=($(ls -l $cur_dir | cut -d " " -f 1- --output-delimiter="#"))

  for (( i=1;i<${#res[@]}; i++ ))
  do
    data=${res[$i]}
    readarray -d "#" -t dd <<< $data

    file_name=${dd[ (( ${#dd[@]}   -1 )) ]}
    file_name=${file_name%$'\n'}
    perm=${dd[0]}

    if [ "${perm:0:1}" = "d" ]; then
      continue
    fi

    if [ "${perm:3:1}" = "x" ] || [ "${perm:6:1}" = "x" ] || [ "${perm:9:1}" = "x" ]; then
      echo
      echo "$file_name is currently executable!"
      echo ${res[$i]} | cut -d "#" -f 1- --output-delimiter=" "
      echo "Eije filename $cur_dir/$file_name"

      chmod ugo-x "$cur_dir/$file_name"
      echo "$file_name's permission is now changing!"
      echo ${res[$i]} | cut -d "#" -f 1- --output-delimiter=" " | cut -d "x" -f 1- --output-delimiter="-"
      echo
    else
      echo
      echo ${res[$i]} | cut -d "#" -f 1- --output-delimiter=" "
      echo "$file_name is currently not executable!"
      echo
    fi
  done


  echo "exiting directory: $cur_dir"
  echo
}






if (( $# == 0 )); then
  temp=$0
  readarray -d "/" -t tempp <<< $temp
  dir="$(pwd)"
  for ((i=1; i<${#tempp[@]}-1; i++))
  do
    dir="$dir${tempp[i]}/"
  done
  working_dir=$dir
elif [ -d $1 ]; then
  working_dir=$1
else
  echo "Invalid dir"
  exit 0
fi

do_operation $working_dir
