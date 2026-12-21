---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-21 08:58:05 EST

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
| CPU Cores (start) | 93 |
| CPU Cores (end) | 73 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 151 |
| Sample Rate | 2.52/sec |
| Health Score | 158% |
| Threads | 11 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 27 |
| Sample Rate | 0.45/sec |
| Health Score | 28% |
| Threads | 11 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (5 unique values: 73-93 cores)</summary>

```
1797861123 93
1797861128 93
1797861133 93
1797861138 93
1797861143 93
1797861148 93
1797861153 93
1797861158 93
1797861163 84
1797861168 84
1797861173 84
1797861178 84
1797861183 84
1797861188 85
1797861193 85
1797861198 85
1797861203 85
1797861208 85
1797861213 85
1797861218 76
```
</details>

---

