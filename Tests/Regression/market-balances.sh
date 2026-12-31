# Compare every owner balance, including the final resource of the largest price.
balances() {
  local count=$1 held=$2 i amount
  local names=(Ore Water Timber Glass Fiber Fuel Copper Sand Clay Salt Stone Quartz Resin Grain Ink)
  for ((i=1;i<=count;i++)); do
    if (( i > 1 )); then printf ' | '; fi
    amount=$((held*i))
    printf '%s %d/1000 (%d held)' "${names[i-1]}" "$((500-amount))" "$amount"
  done
}
