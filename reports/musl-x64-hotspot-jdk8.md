---
layout: default
title: musl-x64-hotspot-jdk8
---

## musl-x64-hotspot-jdk8 - ✅ PASS

**Date:** 2026-12-09 10:49:42 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk8 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 83 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1171 |
| Sample Rate | 19.52/sec |
| Health Score | 1220% |
| Threads | 12 |
| Allocations | 0.0 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1263 |
| Sample Rate | 21.05/sec |
| Health Score | 1316% |
| Threads | 16 |
| Allocations | 0.0 |

<details>
<summary>CPU Timeline (3 unique values: 78-85 cores)</summary>

```
1796831088 83
1796831093 83
1796831098 83
1796831103 83
1796831108 83
1796831113 83
1796831118 83
1796831123 83
1796831128 83
1796831134 83
1796831139 83
1796831144 85
1796831149 85
1796831154 85
1796831159 85
1796831164 78
1796831169 78
1796831174 78
1796831179 78
1796831184 78
```
</details>

---

