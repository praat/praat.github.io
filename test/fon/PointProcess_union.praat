# Union should include the shared time exactly once.
left = Create empty PointProcess: "left", 0, 4
Add point: 1
Add point: 2
right = Create empty PointProcess: "right", 0, 4
Add point: 2
Add point: 3
selectObject: left, right
merged = Union
n = Get number of points
assert n = 3
for i to 3
	t = Get time from index: i
	assert t = i
endfor

# Single insertion ignores an existing time, including the last one.
Add point: 2
Add point: 3
n = Get number of points
assert n = 3

# Keep distinct times even if they are very close.
Add point: 3 + 2^(-40)
n = Get number of points
assert n = 4
t = Get time from index: 4
assert t = 3 + 2^(-40)

# Bulk addition explicitly permits repeated points.
selectObject: right
Add points: { 3 }
n = Get number of points
assert n = 3
removeObject: left, right, merged
