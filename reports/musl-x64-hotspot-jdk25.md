---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-08 16:13:43 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 63 |
| CPU Cores (end) | 71 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 72 |
| Sample Rate | 1.20/sec |
| Health Score | 75% |
| Threads | 10 |
| Allocations | 87 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 7 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (5 unique values: 63-71 cores)</summary>

```
1796764104 63
1796764109 66
1796764114 66
1796764119 66
1796764124 66
1796764129 66
1796764134 66
1796764139 66
1796764144 66
1796764149 67
1796764154 67
1796764159 67
1796764164 67
1796764169 67
1796764174 67
1796764179 67
1796764184 69
1796764189 69
1796764194 69
1796764199 69
```
</details>

---

