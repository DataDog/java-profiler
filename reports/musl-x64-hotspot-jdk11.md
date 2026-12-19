---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-19 07:46:49 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 52 |
| CPU Cores (end) | 53 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 133 |
| Sample Rate | 2.22/sec |
| Health Score | 139% |
| Threads | 10 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 5 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (5 unique values: 52-58 cores)</summary>

```
1797684099 52
1797684104 52
1797684109 54
1797684114 54
1797684119 56
1797684124 56
1797684129 56
1797684134 56
1797684139 56
1797684144 56
1797684149 56
1797684154 56
1797684159 56
1797684164 56
1797684169 58
1797684174 58
1797684179 58
1797684184 58
1797684189 58
1797684194 58
```
</details>

---

