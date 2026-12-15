---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-15 14:35:29 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 31 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 80 |
| Sample Rate | 1.33/sec |
| Health Score | 83% |
| Threads | 10 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 8 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (5 unique values: 31-64 cores)</summary>

```
1797363105 31
1797363110 31
1797363115 31
1797363120 39
1797363125 39
1797363130 39
1797363135 39
1797363140 44
1797363145 44
1797363150 44
1797363155 64
1797363160 64
1797363165 64
1797363170 64
1797363175 64
1797363180 64
1797363185 64
1797363190 64
1797363195 64
1797363200 64
```
</details>

---

